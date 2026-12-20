# Linkpoint Viewer for Linux
cmake_minimum_required(VERSION 3.21)
project(linkpoint-linux VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# CI test environment (cycle 635; Android 7cfb4851..8003e9d5:
# unset testedAbi killed managed-device setup, cache-restored
# system image kept breaking it). Linux translation: in CI the
# tested arch is explicit (x86_64 = base linuxX64, arm64 =
# base linuxArm64), the Qt/toolchain/base-.so environment is
# installed fresh every run and never cache-restored (see
# .github/workflows/ci.yml), and unset/unknown/mismatched arch
# fails configure BY NAME before any test — never an
# unset-provider crash mid-setup. Contract:
# CiTestEnvironmentPolicy.h D-C635-1..4. Local non-CI
# configure is unchanged.
option(LINKPOINT_CI_TEST "CI test-environment policy" OFF)
set(LINKPOINT_TESTED_ARCH "" CACHE STRING
    "Explicit tested arch for CI: x86_64 (linuxX64) or arm64 (linuxArm64)")
if(LINKPOINT_CI_TEST)
    if(NOT LINKPOINT_TESTED_ARCH)
        message(FATAL_ERROR
            "linkpoint: LINKPOINT_TESTED_ARCH is unset in CI; "
            "pass x86_64 (base linuxX64) or arm64 (base "
            "linuxArm64) explicitly (cycle 635)")
    endif()
    if(NOT LINKPOINT_TESTED_ARCH MATCHES "^(x86_64|arm64)$")
        message(FATAL_ERROR
            "linkpoint: LINKPOINT_TESTED_ARCH="
            "${LINKPOINT_TESTED_ARCH} is not a tested arch; "
            "use x86_64 or arm64 exactly (cycle 635)")
    endif()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$" AND
       NOT LINKPOINT_TESTED_ARCH STREQUAL "x86_64")
        message(FATAL_ERROR
            "linkpoint: tested arch ${LINKPOINT_TESTED_ARCH} "
            "does not match host ${CMAKE_SYSTEM_PROCESSOR} "
            "(cycle 635)")
    endif()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$" AND
       NOT LINKPOINT_TESTED_ARCH STREQUAL "arm64")
        message(FATAL_ERROR
            "linkpoint: tested arch ${LINKPOINT_TESTED_ARCH} "
            "does not match host ${CMAKE_SYSTEM_PROCESSOR} "
            "(cycle 635)")
    endif()
    message(STATUS
        "linkpoint (CI): tested arch ${LINKPOINT_TESTED_ARCH} "
        "explicit, environment fresh (never cache-restored)")
endif()

# --- linkpoint-base ---------------------------------------------------
# The shared core compiles to a native shared library (linuxX64 /
# linuxArm64) with a C ABI; the shell calls it through its own
# contract header include/linkpoint_base.h. Since linkpoint-base
# PR #38 (4d4101fc, cycle 645) the base declares sharedLib
# binaries (baseName "linkpointbase") and a v*.*.* tag publishes
# per-arch tarballs linkpoint-base-<version>-linux-<x64|arm64>
# .tar.gz containing exactly liblinkpointbase.so +
# liblinkpointbase_api.h, with SHA256SUMS.txt and provenance
# attestation. The pre-release invented names
# liblinkpoint_base.so / linkpoint_base.h are never produced;
# pointing LINKPOINT_BASE_DIR at a legacy-named or incomplete
# directory is a configure-time error naming the missing
# canonical file (D-C645-1/3), not a link/load failure.
# No base release has been fetched or linked here yet (U-66
# pending); until then leave LINKPOINT_BASE_DIR unset and
# build only the harness suite against the labelled stub.
set(LINKPOINT_BASE_DIR "" CACHE PATH
    "Directory holding liblinkpointbase.so + liblinkpointbase_api.h (extracted linkpoint-base linux release tarball)")
if(LINKPOINT_BASE_DIR)
    foreach(_lp_base_file liblinkpointbase.so liblinkpointbase_api.h)
        if(NOT EXISTS "${LINKPOINT_BASE_DIR}/${_lp_base_file}")
            message(FATAL_ERROR
                "linkpoint: LINKPOINT_BASE_DIR=${LINKPOINT_BASE_DIR} "
                "does not hold ${_lp_base_file}; extract the "
                "linkpoint-base-<version>-linux-<x64|arm64>.tar.gz "
                "release tarball for this arch (cycle 645, "
                "D-C645-1/3; legacy liblinkpoint_base.so is not "
                "produced by linkpoint-base)")
        endif()
    endforeach()
    # ELF/arch + directory-shape gate (cycle 646,
    # D-C646-1..4): existence alone let a wrong-arch,
    # truncated, non-ELF, symlinked or empty artifact
    # through to a link/load failure. The extracted
    # directory must hold exactly the canonical pair as
    # regular non-empty files, and the .so ELF header
    # must be ELF64 little-endian ET_DYN whose e_machine
    # matches this host (62 = linuxX64, 183 = linuxArm64)
    # — named at configure time, with or without Qt.
    file(GLOB _lp_base_entries "${LINKPOINT_BASE_DIR}/*")
    list(LENGTH _lp_base_entries _lp_base_count)
    if(NOT _lp_base_count EQUAL 2)
        message(FATAL_ERROR
            "linkpoint: LINKPOINT_BASE_DIR=${LINKPOINT_BASE_DIR} "
            "holds ${_lp_base_count} entries, not exactly the "
            "canonical pair (cycle 646, D-C646-3)")
    endif()
    foreach(_lp_base_entry IN LISTS _lp_base_entries)
        get_filename_component(_lp_base_name
            "${_lp_base_entry}" NAME)
        if(_lp_base_name STREQUAL "liblinkpoint_base.so" OR
           _lp_base_name STREQUAL "linkpoint_base.h")
            message(FATAL_ERROR
                "linkpoint: legacy ${_lp_base_name} in "
                "LINKPOINT_BASE_DIR is never produced by "
                "linkpoint-base (cycle 646, D-C646-3)")
        endif()
        if(IS_SYMLINK "${_lp_base_entry}" OR
           IS_DIRECTORY "${_lp_base_entry}")
            message(FATAL_ERROR
                "linkpoint: ${_lp_base_name} in "
                "LINKPOINT_BASE_DIR is not a regular file "
                "(cycle 646, D-C646-3)")
        endif()
        file(SIZE "${_lp_base_entry}" _lp_base_size)
        if(_lp_base_size EQUAL 0)
            message(FATAL_ERROR
                "linkpoint: ${_lp_base_name} in "
                "LINKPOINT_BASE_DIR is empty "
                "(cycle 646, D-C646-3)")
        endif()
    endforeach()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
        set(_lp_base_machine "3e00")
        set(_lp_base_arch "x64 (linuxX64)")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
        set(_lp_base_machine "b700")
        set(_lp_base_arch "arm64 (linuxArm64)")
    else()
        message(FATAL_ERROR
            "linkpoint: host processor "
            "${CMAKE_SYSTEM_PROCESSOR} has no linkpoint-base "
            "linux artifact; refusing to guess an expected "
            "e_machine (cycle 646, D-C646-2/4)")
    endif()
    string(CONCAT _lp_base_so "${LINKPOINT_BASE_DIR}/" "liblinkpointbase.so")
    file(READ "${_lp_base_so}" _lp_base_hex HEX LIMIT 64)
    string(TOLOWER "${_lp_base_hex}" _lp_base_hex)
    string(LENGTH "${_lp_base_hex}" _lp_base_hex_len)
    if(NOT _lp_base_hex_len EQUAL 128)
        message(FATAL_ERROR
            "linkpoint: base .so is shorter than a 64-byte "
            "ELF header (cycle 646, D-C646-1 too-short)")
    endif()
    string(SUBSTRING "${_lp_base_hex}" 0 8 _lp_elf_magic)
    string(SUBSTRING "${_lp_base_hex}" 8 2 _lp_elf_class)
    string(SUBSTRING "${_lp_base_hex}" 10 2 _lp_elf_data)
    string(SUBSTRING "${_lp_base_hex}" 12 2 _lp_elf_version)
    string(SUBSTRING "${_lp_base_hex}" 32 4 _lp_elf_type)
    string(SUBSTRING "${_lp_base_hex}" 36 4 _lp_elf_machine)
    string(SUBSTRING "${_lp_base_hex}" 104 4 _lp_elf_ehsize)
    if(NOT _lp_elf_magic STREQUAL "7f454c46" OR
       NOT _lp_elf_class STREQUAL "02" OR
       NOT _lp_elf_data STREQUAL "01" OR
       NOT _lp_elf_version STREQUAL "01" OR
       NOT _lp_elf_type STREQUAL "0300" OR
       NOT _lp_elf_ehsize STREQUAL "4000")
        message(FATAL_ERROR
            "linkpoint: base .so is not an ELF64 "
            "little-endian ET_DYN shared object "
            "(cycle 646, D-C646-1)")
    endif()
    if(NOT _lp_elf_machine STREQUAL "${_lp_base_machine}")
        message(FATAL_ERROR
            "linkpoint: base .so e_machine=${_lp_elf_machine} "
            "does not match host ${_lp_base_arch}; extract "
            "the tarball for this arch "
            "(cycle 646, D-C646-2 arch-mismatch)")
    endif()
    message(STATUS
        "linkpoint (base): ELF64 ET_DYN e_machine matches "
        "${_lp_base_arch} (cycle 646)")
endif()

# --- Qt 6 app ----------------------------------------------------------
# Qt 6 is NOT installed on this VM (no qmake6, no Qt6 CMake packages,
# Nov 30, 2026). Do NOT download it here: disk is at the 55 GB floor.
# Install from the distro on a dev machine (e.g. `apt install
# qt6-base-dev`) and this target configures. The failure is honest and
# labelled: Qt proof is PENDING, not claimed.
find_package(Qt6 QUIET COMPONENTS Widgets Concurrent)
if(Qt6_FOUND AND LINKPOINT_BASE_DIR)
    add_executable(linkpoint
        src/main.cpp
        src/LoginDialog.cpp
        src/SessionController.cpp
        src/WorldToolsPanel.cpp
        src/FriendsPanel.cpp
        src/LanguageSettingsDialog.cpp
        src/ViewportHostWidget.cpp
        include/linkpoint_linux/LoginDialog.h
        include/linkpoint_linux/SessionController.h
        include/linkpoint_linux/WorldToolsPanel.h
        include/linkpoint_linux/FriendsPanel.h
        include/linkpoint_linux/FriendsPanelPolicy.h
        include/linkpoint_linux/FriendsNarrowPanelPolicy.h
        include/linkpoint_linux/LanguageSettingsDialog.h
        include/linkpoint_linux/ViewportHostWidget.h
        include/linkpoint_linux/WorldTools.h
        include/linkpoint_linux/LanguagePicker.h
        include/linkpoint_linux/Version.h
        include/linkpoint_linux/XmlGuard.h
        include/linkpoint_linux/PoseCoordination.h
        include/linkpoint_linux/HttpResponseCap.h
        include/linkpoint_linux/RlvaEngine.h
        include/linkpoint_linux/LocalizationCatalog.h
        include/linkpoint_linux/LocalizationCallSites.h
        include/linkpoint_linux/Math.h
        include/linkpoint_linux/InventoryStreaming.h
        include/linkpoint_linux/ShoppingSheets.h
        include/linkpoint_linux/SearchActions.h
        include/linkpoint_linux/AgentPosition.h
        include/linkpoint_linux/MaterialFreshness.h
        include/linkpoint_linux/TeleportFailurePolicy.h
        include/linkpoint_linux/SocialProfileContacts.h
        include/linkpoint_linux/ViewportStagedMigration.h
        include/linkpoint_linux/ObservableMigration.h
        include/linkpoint_linux/ReleaseSymbolPolicy.h
        include/linkpoint_linux/CiTestEnvironmentPolicy.h
        include/linkpoint_linux/RenderAttemptRecoveryPolicy.h
        include/linkpoint_linux/RenderAttemptDurabilityPolicy.h
        include/linkpoint_linux/RenderAttemptGatePolicy.h
        include/linkpoint_linux/RenderAttemptConsumerPolicy.h
        include/linkpoint_linux/RenderAttemptSurfacePolicy.h
        include/linkpoint_linux/BaseReleaseArtifactPolicy.h
        include/linkpoint_linux/BaseArtifactElfPolicy.h
        include/linkpoint_linux/SessionRecoveryPolicy.h
        include/linkpoint_linux/InventoryVerbPolicy.h
        include/linkpoint_linux/InventoryVerbConsumer.h
        include/linkpoint_linux/InventoryVerbLifecyclePolicy.h
        include/linkpoint_linux/BaseTarballExtractionPolicy.h
        include/linkpoint_linux/ConnectResultRetentionPolicy.h
        include/linkpoint_linux/ConnectFailureNoticePolicy.h
        include/linkpoint_linux/ReconnectRetryTokenPolicy.h
        include/linkpoint_linux/ReconnectRetryResolutionPolicy.h
        include/linkpoint_linux/ReconnectRetryBudgetPolicy.h
        include/linkpoint_linux/LocaleDecimalParsePolicy.h
        include/linkpoint_linux/LocaleDecimalFormatPolicy.h
        include/linkpoint_linux/DockedPaneReopenPolicy.h
        include/linkpoint_linux/DockedPaneReopenConsumerPolicy.h
        include/linkpoint_linux/DockedPaneReopenLifecyclePolicy.h
        include/linkpoint_linux/SnapshotRendererPolicy.h
        include/linkpoint_linux/SnapshotRendererConsumerPolicy.h
        include/linkpoint_linux/SnapshotReadyPayloadPolicy.h
        include/linkpoint_linux/FlexiblePrimStepPolicy.h
        include/linkpoint_linux/FlexiblePrimConsumerPolicy.h
        include/linkpoint_linux/UiAudioCuePolicy.h
        include/linkpoint_linux/UiAudioCueConsumerPolicy.h
        include/linkpoint_linux/GroupSnoozeConsumerPolicy.h
        include/linkpoint_linux/GroupSnoozeLifecyclePolicy.h
        include/linkpoint_linux/UiAudioCueVolumePolicy.h
        include/linkpoint_linux/IkConstraintArbitrationPolicy.h
        include/linkpoint_linux/PlacesSwitchRowPolicy.h
        include/linkpoint_linux/PrecisionSliderPolicy.h
        include/linkpoint_linux/PlacesTravelPolicy.h
        include/linkpoint_linux/SettingsSearchPolicy.h
        include/linkpoint_linux/InventorySharePickerPolicy.h
        include/linkpoint_linux/OutfitItemActionsPolicy.h
        include/linkpoint_linux/J2kSizGuardPolicy.h
        include/linkpoint_linux/OutfitRemoveLinkGuardPolicy.h
        include/linkpoint_linux/EmptyLostAndFoundPolicy.h
        include/linkpoint_linux/LindenSpendGuardrailPolicy.h
        include/linkpoint_linux/LindenLedgerStorePolicy.h
        include/linkpoint_linux/VerifiedPeerPolicy.h
        include/linkpoint_linux/HudSharedMediaPolicy.h
        include/linkpoint_linux/IncomingOfferPolicy.h
        include/linkpoint_linux/LocalizedMessageBannerPolicy.h
        include/linkpoint_linux/FindOriginalPolicy.h
        include/linkpoint_linux/TeleportRecoveryPolicy.h
        include/linkpoint_linux/MediaVramPolicy.h
        include/linkpoint_linux/StagedSoundClearPolicy.h
        include/linkpoint_linux/AccessibleStatusPolicy.h
        include/linkpoint_linux/WearableSaveSnapshotPolicy.h
        include/linkpoint_linux/ParcelEditDraftPolicy.h
        include/linkpoint_linux/BoundedSwitcherOverflowPolicy.h
        include/linkpoint_linux/OutfitLookbookPolicy.h
        include/linkpoint_linux/ReconnectTransientPreservePolicy.h
        include/linkpoint_linux/CommerceConfirmationPolicy.h
        include/linkpoint_linux/StylusHoverPolicy.h
        include/linkpoint_linux/CockpitDragDropPolicy.h
        include/linkpoint_linux/ToggleSelectionSemanticsPolicy.h
        include/linkpoint_linux/RlvaDropHostPolicy.h
        include/linkpoint_linux/OpenThreadImAnnouncerPolicy.h
        include/linkpoint_linux/InThreadImSwitcherPolicy.h
        include/linkpoint_linux/ConferenceChatAnnouncerPolicy.h
        include/linkpoint_linux/BiometricDismissalGatePolicy.h
        include/linkpoint_linux/KickedDisconnectBannerPolicy.h
        include/linkpoint_linux/DestinationHealthBadgePolicy.h
        include/linkpoint_linux/BiometricPreferencePolicy.h
        include/linkpoint_linux/BadgeA11yExactlyOncePolicy.h
        include/linkpoint_linux/LandmarkFavoritesPolicy.h
        include/linkpoint_linux/ActiveGridSelectionPolicy.h
        include/linkpoint_linux/PostProcessDirtyKeyPolicy.h
        include/linkpoint_linux/SealedReasonPolicy.h
        include/linkpoint_linux/AccessibleValueFormatterPolicy.h
        include/linkpoint_linux/BoundedLoaderCloseGuardPolicy.h
        include/linkpoint_linux/LocaleCollationSortPolicy.h
        include/linkpoint_linux/CameraBookmarkBoolDecodePolicy.h
        include/linkpoint_linux/RlvaHudGatePolicy.h
        include/linkpoint_linux/RlvaStandTeleportPolicy.h
        include/linkpoint_linux/NotecardDraftPolicy.h
        include/linkpoint_linux/SavedAccountUnlockPolicy.h
        include/linkpoint_linux/RegionRestartPolicy.h
        include/linkpoint_linux/OutfitPrefetchQueuePolicy.h
        include/linkpoint_linux/RlvaNameLocationHostPolicy.h
        include/linkpoint_linux/BiometricFailureAnnouncePolicy.h
        include/linkpoint_linux/RlvaTelemetryRegionPolicy.h
        include/linkpoint_linux/LocalizationLintPolicy.h
        include/linkpoint_linux/RegionHandoffPolicy.h
        include/linkpoint_linux/UiSoundCachePublishPolicy.h
        include/linkpoint_linux/UiSoundHostStorePolicy.h
        include/linkpoint_linux/GesturePickerLoadStatePolicy.h
        include/linkpoint_linux/GroupChatFlushPolicy.h
        include/linkpoint_linux/UiSoundEventCuePolicy.h
        include/linkpoint_linux/OutboundChatQueuePolicy.h
        include/linkpoint_linux/HttpDeadlinePolicy.h
        include/linkpoint_linux/RlvaTouchDistancePolicy.h
        include/linkpoint_linux/KeywordAlertCuePolicy.h
        include/linkpoint_linux/AlertCuePolicy.h
        include/linkpoint_linux/HudTouchPositionPolicy.h
        include/linkpoint_linux/GestureMergeLoadedPolicy.h
        include/linkpoint_linux/StreamMetaStalePolicy.h
        include/linkpoint_linux/NotecardEmbeddedMarkerPolicy.h
        include/linkpoint_linux/TypingPeerExpiryPolicy.h
        include/linkpoint_linux/QuickReplyToastPolicy.h
        include/linkpoint_linux/McpConnectionBlockPolicy.h
        include/linkpoint_linux/RlvaReachBlockedNoticePolicy.h
        include/linkpoint_linux/RadarCompassBearingPolicy.h
        include/linkpoint_linux/RadarDetailBearingPolicy.h
        include/linkpoint_linux/PeopleResidentFallbackPolicy.h
        include/linkpoint_linux/SettingsPanelSearchPolicy.h
        include/linkpoint_linux/OverlayGatePolicy.h
        include/linkpoint_linux/FarTouchGatePolicy.h
        include/linkpoint_linux/RawTextureHandoffPolicy.h
        include/linkpoint_linux/RadialPieSlicePolicy.h
        include/linkpoint_linux/SamePositionBearingPolicy.h
        include/linkpoint_linux/GroupBanAccessPolicy.h
        include/linkpoint_linux/SoftwareShadowGatePolicy.h
        include/linkpoint_linux/OffscreenPassGatePolicy.h
        include/linkpoint_linux/SkinningInstancingGatePolicy.h
        include/linkpoint_linux/GroundSitTeleportQueuePolicy.h
        include/linkpoint_linux/SoftwareGlSurfacePacingPolicy.h
        include/linkpoint_linux/ShaderVariantWarmupGatePolicy.h
        include/linkpoint_linux/DisplayVersionRollPolicy.h
        include/linkpoint_linux/GpuMipmapGatePolicy.h
        include/linkpoint_linux/AppearanceSyncEpochPolicy.h
        include/linkpoint_linux/EepSliderL10nPolicy.h
        include/linkpoint_linux/LandmarkFallbackL10nPolicy.h
        include/linkpoint_linux/ShapeCategoryL10nPolicy.h
        include/linkpoint_linux/DpadMinimapL10nPolicy.h
        include/linkpoint_linux/PrimFlagL10nPolicy.h
        include/linkpoint_linux/BugReportStatusL10nPolicy.h
        include/linkpoint_linux/CanonicalClipboardL10nPolicy.h
        include/linkpoint_linux/OutfitCopyRollbackPolicy.h
        include/linkpoint_linux/ParcelStreamGuardPolicy.h
        include/linkpoint_linux/GridSplashWebPreviewErrorL10nPolicy.h
        include/linkpoint_linux/ChatComposerAssistPolicy.h
        include/linkpoint_linux/VideoRecorderErrorL10nPolicy.h
        include/linkpoint_linux/EstateToolsL10nPolicy.h
        include/linkpoint_linux/SlashCommandL10nPolicy.h
        include/linkpoint_linux/VoiceBadgeL10nPolicy.h
        include/linkpoint_linux/SharedMediaStateL10nPolicy.h
        include/linkpoint_linux/PoserSellLandL10nPolicy.h
        include/linkpoint_linux/GridSplashEndpointL10nPolicy.h
        include/linkpoint_linux/ChatLogLabelL10nPolicy.h
        include/linkpoint_linux/ShellErrorFallbackL10nPolicy.h
        include/linkpoint_linux/BuyLandValidationL10nPolicy.h
        include/linkpoint_linux/ClipboardPasteRootL10nPolicy.h
        include/linkpoint_linux/BugReportUploadL10nPolicy.h
        include/linkpoint_linux/BugReportNoticeL10nPolicy.h
        include/linkpoint_linux/BugReportTitleL10nPolicy.h
        include/linkpoint_linux/CacheOperationL10nPolicy.h
        include/linkpoint_linux/LocalRegionStartL10nPolicy.h
        include/linkpoint_linux/HostLabelL10nPolicy.h
        include/linkpoint_linux/PipAnnouncementL10nPolicy.h
        include/linkpoint_linux/PluralEllipsisL10nPolicy.h
        include/linkpoint_linux/PrivacySpokenL10nPolicy.h
        include/linkpoint_linux/LogoCrystalL10nPolicy.h
        include/linkpoint_linux/MicProgressPostPolicy.h
        include/linkpoint_linux/BomPickerGenerationPolicy.h
        include/linkpoint_linux/PlanetViewportL10nPolicy.h
        include/linkpoint_linux/ExpandableStateL10nPolicy.h
        include/linkpoint_linux/CacheTelemetryL10nPolicy.h
        include/linkpoint_linux/AoPerSlotConfigPolicy.h)
    target_include_directories(linkpoint PRIVATE
        include ${LINKPOINT_BASE_DIR})
    # Canonical shell version (cycle 452): the project VERSION
    # above is the ONE place it is written; stamp it into the
    # binary as LINKPOINT_VERSION for the Qt application
    # version and the login viewer_version. No source file
    # carries a copy of the literal.
    target_compile_definitions(linkpoint PRIVATE
        LINKPOINT_VERSION="${PROJECT_VERSION}")
    # Install rules (cycle 452): previously none existed, so
    # there was no defined install layout for the binary or
    # its desktop entry. Inside the Qt+base guard because the
    # target only exists there; no packaging (CPack/AppStream)
    # is claimed — see docs/C452-VERSION-METADATA-PARAMETERS.md.
    install(TARGETS linkpoint RUNTIME DESTINATION bin)
    install(FILES packaging/linkpoint.desktop
        DESTINATION share/applications)
    # Release symbol policy (cycle 634, Joe's directive Dec 15,
    # 2026: do NOT minify the shipped app; keep rules are not
    # the fix — Android 7cfb4851). Linux translation: the
    # shipped binary keeps its symbols and debug info (-g,
    # optimisation untouched), resources ship unshrunk, and a
    # strip / section-discard flag in any release flag set is
    # a configure-time error, not a silent packaging step.
    # No mapping file exists by design; SYMBOLS-NOTE.txt ships
    # in its place. Contract: ReleaseSymbolPolicy.h D-C634-1..4.
    foreach(_lp_flag_var CMAKE_CXX_FLAGS CMAKE_EXE_LINKER_FLAGS
            CMAKE_SHARED_LINKER_FLAGS CMAKE_CXX_FLAGS_RELEASE
            CMAKE_EXE_LINKER_FLAGS_RELEASE
            CMAKE_SHARED_LINKER_FLAGS_RELEASE)
        if(DEFINED ${_lp_flag_var} AND
           "${${_lp_flag_var}}" MATCHES
           "(^| )-Wl,-s(,| |$)|(^| )-Wl,-x(,| |$)|(^| )-s( |$)|--strip|--gc-sections")
            message(FATAL_ERROR
                "linkpoint: ${_lp_flag_var} carries a strip/"
                "section-discard flag, forbidden in release "
                "builds (cycle 634, Joe's Dec 15 2026 directive: "
                "do not minify or strip the shipped app)")
        endif()
    endforeach()
    target_compile_options(linkpoint PRIVATE -g)
    install(FILES packaging/SYMBOLS-NOTE.txt
        DESTINATION share/doc/linkpoint)
    target_link_libraries(linkpoint PRIVATE
        Qt6::Widgets Qt6::Concurrent
        ${LINKPOINT_BASE_DIR}/liblinkpointbase.so)
    # Install layout (cycle 645, D-C645-4): the base .so
    # installs to lib/linkpoint/ and the binary finds it
    # via $ORIGIN-relative RPATH — no LD_LIBRARY_PATH, no
    # strip (c634 symbol policy above untouched).
    install(FILES ${LINKPOINT_BASE_DIR}/liblinkpointbase.so
        DESTINATION lib/linkpoint)
    set_target_properties(linkpoint PROPERTIES
        BUILD_RPATH "$ORIGIN/../lib/linkpoint"
        INSTALL_RPATH "$ORIGIN/../lib/linkpoint")
    # Strings catalogue (U-63 §8.1, D-U63-L6): the generated .ts files
    # compile to .qm beside the binary (main.cpp loads them at
    # startup). Guarded on LinguistTools so a Qt install without it
    # still configures the app — the .qm step is pending, not faked.
    # The .ts files themselves are generated, never hand-edited
    # (i18n/generate_ts.py). lrelease does NOT check {name}
    # placeholders (G-U63-L2); the generator + the i18n catalogue
    # harness below do.
    find_package(Qt6 QUIET COMPONENTS LinguistTools)
    if(Qt6LinguistTools_FOUND)
        qt_add_translations(linkpoint TS_FILES
            i18n/linkpoint_en.ts
            i18n/linkpoint_fr.ts
            i18n/linkpoint_ja.ts)
        message(STATUS "linkpoint (Qt app): .ts -> .qm enabled")
    else()
        message(STATUS "linkpoint (Qt app): .ts -> .qm SKIPPED — Qt6 LinguistTools not found (Qt proof pending)")
    endif()
    message(STATUS "linkpoint (Qt app): configured against ${LINKPOINT_BASE_DIR}")
else()
    if(NOT Qt6_FOUND)
        message(STATUS "linkpoint (Qt app): SKIPPED — Qt 6 not found (Qt proof pending)")
    endif()
    if(NOT LINKPOINT_BASE_DIR)
        message(STATUS "linkpoint (Qt app): SKIPPED — LINKPOINT_BASE_DIR unset (base .so export pending)")
    endif()
endif()

# Labelled stub, compiled ONCE (cycle 637, D-C637-3):
# the stub TU is 54k lines (~47 s); listing it in every
# harness target recompiled it 328x per CI leg. Every
# harness links this OBJECT library instead; no harness
# lists tools/linkpoint_base_stub.cpp in its sources.
add_library(linkpoint_base_stub_obj OBJECT
    tools/linkpoint_base_stub.cpp)
target_include_directories(linkpoint_base_stub_obj
    PRIVATE include)

# --- Login harness (no Qt) --------------------------------------------
# Proves the C ABI header + the shell's login call shape compile, link
# and run against the stub. This is a LINK CHECK ONLY: the stub never
# performs a login. The real check — harness against the real .so and
# a live login to the local OpenSim — waits on the base export.
add_executable(login_harness
    tools/login_harness.cpp)
target_include_directories(login_harness PRIVATE include)
target_link_libraries(login_harness PRIVATE linkpoint_base_stub_obj)

# --- Animesh harness (no Qt) -----------------------------------------
# Proves the C ABI Animesh surface (U-58) compiles, links and runs
# against the stub. Same standing as login_harness: a LINK CHECK ONLY.
add_executable(animesh_harness
    tools/animesh_harness.cpp)
target_include_directories(animesh_harness PRIVATE include)
target_link_libraries(animesh_harness PRIVATE linkpoint_base_stub_obj)

# --- E-1 sun/moon light harness (no Qt) -----------------------------
# Proves the C ABI E-1 light surface (design §6) compiles, links and
# runs against the stub. Same standing as login_harness: a LINK CHECK
# ONLY.
add_executable(e1_light_harness
    tools/e1_light_harness.cpp)
target_include_directories(e1_light_harness PRIVATE include)
target_link_libraries(e1_light_harness PRIVATE linkpoint_base_stub_obj)

# --- U-59 Lua scripting / automation harness (no Qt) ----------------
# Proves the C ABI macro surface (design §14) compiles, links and
# runs against the stub. Same standing as login_harness: a LINK CHECK
# ONLY. No Lua interpreter, no D-Bus transport, no variables /
# conditionals / loops exist in v1 and none are probed.
add_executable(macro_harness
    tools/macro_harness.cpp)
target_include_directories(macro_harness PRIVATE include)
target_link_libraries(macro_harness PRIVATE linkpoint_base_stub_obj)

# --- Voice gate harness (no Qt) --------------------------------------
# Proves the C ABI voice-gate surface (base 5569886f) compiles, links
# and runs against the stub. Same standing as login_harness: a LINK
# CHECK ONLY. The gate is a policy rule, not a call — no voice
# engine / audio device is opened, no channel is joined.
add_executable(voice_gate_harness
    tools/voice_gate_harness.cpp)
target_include_directories(voice_gate_harness PRIVATE include)
target_link_libraries(voice_gate_harness PRIVATE linkpoint_base_stub_obj)

# --- E-3 punctual (local) lights harness (no Qt) -------------------
# Proves the C ABI E-3 light surface (design §6) compiles, links and
# runs against the stub. Same standing as login_harness: a LINK CHECK
# ONLY. Decode + nearby selection only — no Filament light entities,
# no fade hysteresis, no spot shadow maps are probed.
add_executable(e3_light_harness
    tools/e3_light_harness.cpp)
target_include_directories(e3_light_harness PRIVATE include)
target_link_libraries(e3_light_harness PRIVATE linkpoint_base_stub_obj)

# --- U-60 text-only client mode harness (no Qt) ---------------------
# Proves the C ABI U-60 text-mode surface (design §14) compiles,
# links and runs against the stub. Same standing as login_harness:
# a LINK CHECK ONLY. Settings + gate state, touch/grab verbs,
# landmark verbs, animation verbs, gesture playback — no renderer,
# no TTS/STT, no gesture parse are probed (none exist in this
# contract: the parse is base-internal, speech is shell-side).
add_executable(u60_text_mode_harness
    tools/u60_text_mode_harness.cpp)
target_include_directories(u60_text_mode_harness PRIVATE include)
target_link_libraries(u60_text_mode_harness PRIVATE linkpoint_base_stub_obj)

# --- GPU texture memory eviction harness (no Qt) -------------------
# Proves the C ABI eviction surface (design §6, Android
# 158606e0) compiles, links and runs against the stub. Same
# standing as login_harness: a LINK CHECK ONLY. Policy +
# store accounting only — no discard-level mip shedding, no
# LOD resolver, no lazy flush are probed (none exist in this
# contract, deliberately).
add_executable(eviction_harness
    tools/eviction_harness.cpp)
target_include_directories(eviction_harness PRIVATE include)
target_link_libraries(eviction_harness PRIVATE linkpoint_base_stub_obj)

# --- U-61 camera presets + LEAP-style camera API harness (no Qt) ----
# Proves the C ABI camera surface (design §14, base fe95aaba)
# compiles, links and runs against the stub. Same standing as
# login_harness: a LINK CHECK ONLY. The six preset values are
# pinned contract constants and pass against the stub by design;
# every session call (resolve, settings, apply/save/delete/reset,
# live state, LEAP read-out) fails honestly as base_not_linked.
# No LEAP transport, no Kokua extra presets, no orbit controller,
# no follow-cam symbols are probed (none exist in this contract,
# deliberately).
add_executable(camera_harness
    tools/camera_harness.cpp)
target_include_directories(camera_harness PRIVATE include)
target_link_libraries(camera_harness PRIVATE linkpoint_base_stub_obj)

# --- U-61 camera floater + FoV slider harness (no Qt) --------------
# Proves the C ABI camera-floater surface (design §14 U-61 shell
# follow-up, base fe95aaba; control map translated from the
# Windows session-160 UI spec) compiles, links and runs against
# the stub. Same standing as login_harness: a LINK CHECK ONLY.
# Floater state (selected saved values + draft + dirty flag),
# draft editors (zoom / FoV sliders), commit (SAVE) / discard
# (Esc-cancel), pose JSON readout (defined empty form before any
# pose is published), mode getter, and the LEAP getCamera
# read-only display — no LEAP transport, no numbers-only apply
# call (the B8.11 claim's decision), no Kokua extra presets, no
# orbit controller, no follow-cam symbols are probed (none exist
# in this contract, deliberately).
add_executable(camera_floater_harness
    tools/camera_floater_harness.cpp)
target_include_directories(camera_floater_harness PRIVATE include)
target_link_libraries(camera_floater_harness PRIVATE linkpoint_base_stub_obj)

# --- E-3 punctual-light fade hysteresis harness (no Qt) -------------
# Proves the C ABI fade surface (design §6, LIGHT_FADE_TIME =
# 0.2 s; first shell implementation: iOS NearbyLightFader,
# Apple cycle 6, vectors V1-V6) compiles, links and runs against
# the stub. Same standing as login_harness: a LINK CHECK ONLY.
# The pure visibility function is computed by the stub (pure
# math, like the camera presets) and its V1-V3 numbers are
# checked; every stateful call (create / update / tick /
# nearby / count / fade_for) fails honestly as base_not_linked.
# No Filament light entities, no live-feed symbol are probed
# (none exist in this contract, deliberately).
add_executable(light_fade_harness
    tools/light_fade_harness.cpp)
target_include_directories(light_fade_harness PRIVATE include)
target_link_libraries(light_fade_harness PRIVATE linkpoint_base_stub_obj)

# --- Mesh LOD policy harness (no Qt) ------------------------------
# Proves the C ABI mesh LOD surface (design §6, Android
# sessions 234/235 — CLOSED session 235) compiles, links and
# runs against the stub. Same standing as login_harness: a
# LINK CHECK ONLY. The pure resolver (selectDetail /
# selectName / lodName / radius) is computed by the stub and
# its MeshLodTest vectors (T1-T8) + radius vectors (R1) are
# checked; every stateful fetcher call (create / request /
# peek / face_count / failure) fails honestly as
# base_not_linked. The Qt 6 / Filament mesh-LOD switch and
# the S1 signature-rebuild leg are follow-up, specified in
# docs/MESH-LOD-PARAMETERS.md, not probed here.
add_executable(mesh_lod_harness
    tools/mesh_lod_harness.cpp)
target_include_directories(mesh_lod_harness PRIVATE include)
target_link_libraries(mesh_lod_harness PRIVATE linkpoint_base_stub_obj)

# LOD UI C ABI surface (mirror cycle 14, lod-ui-spec §6/§11):
# lp_lod_json / lp_lod_capabilities_json snapshot getters +
# lp_set_lod_factor / lp_set_draw_distance actions, the
# Settings LOD section + 3D-view debug overlay display rules
# (T1–T11) against a canned payload. Same standing as
# mesh_lod_harness: a LINK CHECK ONLY against the stub.
# The getters fail as base_not_linked; the setters validate
# their range at the boundary first (LP_INVALID_ARGUMENT
# even against the stub) and return LP_NOT_LINKED in range.
# The Qt 6 Settings section + overlay widgets and the live
# snapshot leg are follow-up, specified in
# docs/LOD-UI-PARAMETERS.md, not probed here.
add_executable(lod_ui_harness
    tools/lod_ui_harness.cpp)
target_include_directories(lod_ui_harness PRIVATE include)
target_link_libraries(lod_ui_harness PRIVATE linkpoint_base_stub_obj)

# Teleport-attempt epoch guard C ABI surface (mirror cycle 15,
# Android s236/237): LpTeleportSessionState + attemptId,
# lp_teleport_next_attempt_id / lp_teleport_session /
# lp_teleport_attempt_id / lp_teleport_fail_session (guarded vs
# unguarded) / lp_teleport_retry (synchronous disconnected
# fail) / lp_teleport (lookup-failure threading). Same standing
# as the other harnesses: a LINK CHECK ONLY against the stub.
# Every stateful call fails as base_not_linked; the guard RULE
# is checked against the harness's in-harness reference model
# (the two new Android tests + the disconnected-retry test,
# reproduced vector-for-vector). The live session legs are
# follow-up, specified in docs/RETRY-TELEPORT-PARAMETERS.md,
# not probed here.
add_executable(teleport_harness
    tools/teleport_harness.cpp)
target_include_directories(teleport_harness PRIVATE include)
target_link_libraries(teleport_harness PRIVATE linkpoint_base_stub_obj)

# Teleport overlay C ABI surface (mirror cycle 17, the shell UI
# layer on the cycle-15 epoch-guard pieces): LpTeleportOverlayState
# + lp_teleport_overlay_state / lp_teleport_overlay_retry_enabled /
# lp_teleport_overlay_json, the FAILED-only Retry rule (home branch
# included), guarded lookup-failure surfacing, the explicit dismiss
# rule, and the single named OPEN constant for the FAILED/CANCELLED
# auto-clear decision (COMPLETED's delay(500) is settled trunk
# behaviour). Same standing as the other harnesses: a LINK CHECK
# ONLY against the stub. Every overlay call fails as
# base_not_linked; the overlay RULES are checked against the
# harness's in-harness reference model (U-T1..U-T8). The Qt 6
# overlay widget + Retry button and the live session legs are
# follow-up, specified in docs/TELEPORT-UI-PARAMETERS.md, not
# probed here.
add_executable(teleport_ui_harness
    tools/teleport_ui_harness.cpp)
target_include_directories(teleport_ui_harness PRIVATE include)
target_link_libraries(teleport_ui_harness PRIVATE linkpoint_base_stub_obj)

# U-62 voice moderation + AI noise suppression harness (no Qt) --------
# Proves the C ABI U-62 surface (design §14, base remote main
# 17c9be78; control map translated from the Windows session-172
# moderation-menu spec) compiles, links and runs against the
# stub. Same standing as the other harnesses: a LINK CHECK ONLY.
# The pure parts (the isNearbyChatModerator predicate, the estate /
# parcel-owner checks, the trust-rank ladder, the settings
# parse/serialize) are computed by the stub and their vectors
# (T1a-T1j, T8 + boundaries, P1-P12) are checked; every stateful
# call (moderation context, the four verbs, the self-mute poll,
# the settings getters/setters/apply) fails honestly as
# LP_NOT_LINKED. No engine-APM symbol, no moderation-cap symbol
# that invents OpenSim support, no server-side trust-rank gate
# are probed (none exist in this contract, deliberately).
# The Qt 6 moderation menu + Settings voice-processing section
# and the live session legs are follow-up, specified in
# docs/U62-VOICE-MODERATION-PARAMETERS.md, not probed here.
add_executable(u62_voice_moderation_harness
    tools/u62_voice_moderation_harness.cpp)
target_include_directories(u62_voice_moderation_harness PRIVATE include)
target_link_libraries(u62_voice_moderation_harness PRIVATE linkpoint_base_stub_obj)

# E-3 renderer remainder harness (no Qt) ------------------------------
# Proves the C ABI E-3 remainder surface (design §6, Android
# remote main 022cacfc, sessions 238/239) compiles, links and
# runs against the stub. Same standing as the other harnesses:
# a LINK CHECK ONLY. The pure mapping (candela calibration,
# spot cone, resolveFilamentLights) is computed by the stub
# and its vectors (the Android FilamentLightsTest 17/17
# goldens) are checked; every stateful call (sync create /
# sync / count / applied) fails honestly as base_not_linked.
# No Filament entity, no LightManager call, no projection-
# texture application and no fade tick are probed (none exist
# in this contract, deliberately). The Qt 6 Filament light
# entities + the live session legs (L1-L3) are follow-up,
# specified in docs/E3-RENDERER-REMAINDER-PARAMETERS.md.
add_executable(e3_remainder_harness
    tools/e3_remainder_harness.cpp)
target_include_directories(e3_remainder_harness PRIVATE include)
target_link_libraries(e3_remainder_harness PRIVATE linkpoint_base_stub_obj)

# U-64 in-viewer account creation harness (no Qt) ---------------------
# Proves the C ABI U-64 surface (design §14 U-64, Windows
# session 175 shell spec) compiles, links and runs against the
# stub. Same standing as the other harnesses: a LINK CHECK ONLY.
# The gate (lp_is_second_life_login_server) and the scheme
# parser (lp_join_action_parse) are pure string functions
# (D-U64-L1) computed by the stub, and the spec's §12 vectors
# (T1-T16, T13 gate hosts, T17 LINKS-row gating, T18 prefill
# discipline) are checked against them. No web frame, no modal,
# no prefill reaches a login form through this surface, and no
# live join leg is claimed — never attempt a live join against
# join.secondlife.com. No Registration API, no forgot-password
# URL, no stored-password symbol is probed (none exist in this
# contract, deliberately). The Qt 6 LINKS row + JOIN modal +
# sheets and the live legs (L1-L4) are follow-up, specified in
# docs/U64-ACCOUNT-CREATION-PARAMETERS.md, not probed here.
add_executable(account_creation_harness
    tools/account_creation_harness.cpp)
target_include_directories(account_creation_harness PRIVATE include)
target_link_libraries(account_creation_harness PRIVATE linkpoint_base_stub_obj)

# U-67 recording-consent privacy flag (design §14 U-67;
# Windows session 178 shell spec). The action + getter +
# nearby snapshot are session calls that fail honestly
# (LP_NOT_LINKED) against the stub; the spec's §9 vectors
# (T1-T20) are checked against harness-local reference
# models of the shell-side rules (polarity table §2.1,
# login-push lifecycle §2.2, opted-out count §4,
# capture-mode grey-shape ordering §5) — the count and
# the decision have NO C-ABI symbol of their own (spec
# §7: 0 new names), so the harness models them in plain
# C++ and labels them as models. No live recording leg is
# claimed (U-73 capture does not exist yet). The Qt 6
# Settings PRIVACY section + count pill + Filament
# capture-mode rule are specified in
# docs/U67-RECORDING-CONSENT-PARAMETERS.md, not probed
# here.
add_executable(u67_recording_consent_harness
    tools/u67_recording_consent_harness.cpp)
target_include_directories(u67_recording_consent_harness PRIVATE include)
target_link_libraries(u67_recording_consent_harness PRIVATE linkpoint_base_stub_obj)

# U-68 movement prediction + remote interpolation
# (design §14 U-68; Windows session 179 shell spec).
# The pure functions (phase predicates, predict, ping
# delay/advance, omega rotation, scope-guard predicates)
# are computed by the stub for real — pure arithmetic
# with no session behind them, the same standing as the
# LOD resolver. The session calls (settings /
# capabilities getters, the five setters, the tick)
# fail honestly (LP_NOT_LINKED / rc 1) against the
# stub. The spec's §10 vectors T1–T20 are checked
# against the pure functions where they have one, and
# against harness-local reference models where the
# vector is a shell / core-internal rule with no C-ABI
# symbol of its own (T12 late turn, T14 no-call gate,
# T15 crossing-gate model, T20 own-avatar echo-only).
# No taper-curve symbol is probed (none exists — the
# boundaries only, O-U68-4); no sim-side
# VelocityInterpolateOn/Off send is probed (gated on
# packet-capture verification, G-U68-5); no live
# interpolation leg is claimed (no .so, no Qt 6, no
# Filament 3D view yet). The Qt 6 Settings GRAPHICS
# MOTION SMOOTHING sub-section + per-frame tick wiring
# are specified in
# docs/U68-MOTION-INTERPOLATION-PARAMETERS.md, not
# probed here.
add_executable(motion_interpolation_harness
    tools/motion_interpolation_harness.cpp)
target_include_directories(motion_interpolation_harness PRIVATE include)
target_link_libraries(motion_interpolation_harness PRIVATE linkpoint_base_stub_obj)

# U-63 i18n — English / French / Japanese UI (design §14
# U-63; core LANDED in linkpoint-base remote main
# b72d1104). The pure functions (normalize, map_regional,
# resolve, grid_code) are computed by the stub for real
# and are checked against the core's
# LanguageResolverTest goldens; the session calls
# (preference getter/setter, cap POST, purge-flag
# getter) fail honestly (LP_NOT_LINKED) against the
# stub. lp_language_string has no table in the stub
# (rc 1, base_not_linked) — the fallback ladder
# (request -> English -> key) and the {name}
# substitution are checked against a harness-local
# model built from literals copied verbatim from the
# core table, labelled as a model; no fr/ja text is
# invented. The wider-set ladder steps (pt-PT ->
# pt-BR, en-AU -> en-GB) are proven by the same model
# with the core test's available sets, since the C
# contract resolves against the shipped set {en, fr,
# ja} only. No live i18n leg is claimed (no .so, no
# Qt 6). The Qt 6 .ts catalogue + Settings language
# picker + XDG per-account file are specified in
# docs/U63-I18N-PARAMETERS.md, not probed here.
add_executable(i18n_harness
    tools/i18n_harness.cpp)
target_include_directories(i18n_harness PRIVATE include)
target_link_libraries(i18n_harness PRIVATE linkpoint_base_stub_obj)

# Spot shadows — the viewer's 2 spot shadow maps, gated by
# RenderShadowDetail > 1 (design §6, E-3 remainder; Android
# sessions 241/242, local 22095e8, remote 5c28af5b). The pure
# functions (priority, select) are computed by the stub for real
# and are checked against the 12 SpotShadowTest vectors; the
# session calls (shadow-detail get/set, the applied-shadow flag
# on the sync state) fail honestly (LP_NOT_LINKED / rc 1)
# against the stub. The resolver's radius carry-through (s241
# added radius to FilamentLightSpec) is checked here too. No
# live shadow leg is claimed (no .so, no Qt 6, no Filament 3D
# view yet). The Qt 6 Settings shadow-detail radio rows +
# the syncLights shadow-slot selection + the caster/receiver
# flips (prim Drawn, terrain, dome, sun) are specified in
# docs/SPOT-SHADOWS-PARAMETERS.md, not probed here.
add_executable(spot_shadow_harness
    tools/spot_shadow_harness.cpp)
target_include_directories(spot_shadow_harness PRIVATE include)
target_link_libraries(spot_shadow_harness PRIVATE linkpoint_base_stub_obj)

# U-63 LANGUAGE-section harness (no Qt) ------------------------------
# Mirror cycle 27: the WinUI 3 LANGUAGE section spec (Windows
# session 184) translated to Linux parameters. The section adds
# 0 new C-ABI names (spec §8) — it consumes the cycle-24
# lp_language_* surface — so there is no stub function to add
# here: the stub's existing pure functions are computed for
# real (T1–T3, T6 over resolve, T7 over grid_code) and the
# session calls fail honestly (LP_NOT_LINKED); the picker /
# Apply / status-line / capabilities-map vectors (T4–T5,
# T8–T20) are checked against harness-local reference models,
# labelled as models in the harness. Same standing as the
# other harnesses: a LINK CHECK ONLY. No live language leg is
# claimed (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
# Settings LANGUAGE section + .ts -> .qm catalogue are
# specified in docs/LANGUAGE-SECTION-PARAMETERS.md, not
# probed here.
add_executable(language_section_harness
    tools/language_section_harness.cpp)
target_include_directories(language_section_harness PRIVATE include)
target_link_libraries(language_section_harness PRIVATE linkpoint_base_stub_obj)

# U-69 streaming + priority harness (no Qt) ---------------------------
# Mirror cycle 28: the Windows session-180 streaming spec
# (u69-asset-streaming-spec.md §§0–14) + Apple session-342
# survey (F342.1–F342.8) translated to Linux parameters —
# the STREAMING/PRIORITY half only; the LOD half is cycles
# 13/14. The pure functions (virtual_size, boost_rank,
# discard_levels, pump arithmetic, cap arithmetic,
# pill_total) are computed by the stub for real and are
# checked against the spec's T1/T3/T4/T5/T6/T15/T20
# goldens; the session calls (the two JSON getters,
# fetch_now, tick) fail honestly (rc 1 / LP_NOT_LINKED)
# against the stub. The queue-ordering / gate / cache
# vectors (T2/T8/T9/T10/T11/T12/T13/T14/T16/T17/T18/
# T19) are harness-local reference models, labelled as
# models in the harness. Same standing as the other
# harnesses: a LINK CHECK ONLY. No live streaming leg
# is claimed (no .so, no Qt 6, no Filament 3D view
# yet). The Diagnostics STREAMING card (§3.2 honesty
# core) + the M3 pill + the on-demand entry points are
# specified in docs/U69-ASSET-STREAMING-PARAMETERS.md,
# not probed here.
add_executable(streaming_harness
    tools/streaming_harness.cpp)
target_include_directories(streaming_harness PRIVATE include)
target_link_libraries(streaming_harness PRIVATE linkpoint_base_stub_obj)

# Spot projector pass harness (no Qt) -----------------------------------
# Mirror cycle 29: the Android sessions 244/245 projector pass
# (SpotProjector.kt + SpotProjectorTest 19/19) translated to the
# Linux C ABI contract — the resolver + texture-coordinate math +
# prefetch/residency surface ONLY. The pure functions (origin,
# range, to_tc, inside_cone, focus_lod, diffuse_edge_fade,
# ambient_radial_falloff, projector_lod, resolve) are computed by
# the stub for real and are checked against the Android goldens;
# the session calls (prefetch, texture_width) fail honestly
# (LP_NOT_LINKED / LP_INVALID_ARGUMENT) against the stub. The
# material-side postLighting term is Android session 246, NOT
# this cycle — no selectBoundProjector / suppression symbol is
# declared here. Same standing as the other harnesses: a LINK
# CHECK ONLY. No live projector leg is claimed (no .so, no Qt 6,
# no Filament 3D view yet). The Filament projector application
# is specified in docs/SPOT-PROJECTOR-PARAMETERS.md, not probed
# here.
add_executable(spot_projector_harness
    tools/spot_projector_harness.cpp)
target_include_directories(spot_projector_harness PRIVATE include)
target_link_libraries(spot_projector_harness PRIVATE linkpoint_base_stub_obj)

# U-65 Omnifilter + CmdLine harness (no Qt) ---------------------------
# Mirror cycle 30: the landed U-65 core (linkpoint-base remote main
# 679aebeb, local base-seed aeda00d) + the Windows loop session-189
# C-ABI claim pre-stage (u65-cabi-claim-prestage.md, the authority
# this cycle) + the session-176 WinUI 3 shell spec
# (u65-omnifilter-spec.md §§0–12, §9 counts superseded by the
# pre-stage) translated to Linux parameters. The pure functions
# (match_strings / search_strings / rule_matches / reply_delay_ms
# / dialog_content / parse_offer_region / first_word / args_after
# / command_for_word / default_word / parse_position / parse_dice
# / evaluate_calc / parse_camera_spec / format_camera_spec /
# source_from_ordinal / match_kind_from_ordinal) are computed by
# the stub for real and are checked against the spec's T1–T20 +
# the core suite's 56 tests as models; the session calls (the 5
# JSON getters, the 3 actions) fail honestly (return 1 /
# LP_NOT_LINKED, LP_INVALID_ARGUMENT for bad arguments) against
# the stub. The LLSD v4 settings/notecard round-trip is
# core-suite territory (OmnifilterTest settingsRoundTrip /
# notecardRoundTrip) — the stub has no LLSD parser, so the
# harness checks the pinned header/version/filter constants and
# labels the round-trip as a model. Same standing as the other
# harnesses: a LINK CHECK ONLY. No live filter/CmdLine leg is
# claimed (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
# editor floater + filter log + Settings rows + CmdLine settings
# UI + notecard inventory write are specified in
# docs/U65-OMNIFILTER-PARAMETERS.md, not probed here.
add_executable(omnifilter_harness
    tools/omnifilter_harness.cpp)
target_include_directories(omnifilter_harness PRIVATE include)
target_link_libraries(omnifilter_harness PRIVATE linkpoint_base_stub_obj)

# Material pass (mirror cycle 31, E-3 remainder): the postLighting
# term + spot-entity suppression in include/linkpoint_base.h (the
# "Material pass" section). The pure functions (srgb_to_linear /
# distance_attenuation / dlit / projector_diffuse / amb_rgb /
# amb_da / projector_ambiance / projector_term /
# projector_select / projector_suppressed /
# projector_from_resolved / projector_clear) are computed by the
# stub for real and are checked against the Android session-246
# goldens (ProjectorSelectTest 6/6 + SpotProjectorMaterialTest 9/9
# + computed term goldens); there is no session function in this
# section (D-MAT-L2), so there is no session-honesty section in
# the harness. Same standing as the other harnesses: a LINK CHECK
# ONLY. No live term leg is claimed (no .so, no Qt 6, no Filament
# 3D view yet). The Qt 6 consumption (Filament lit-material
# postLighting application + per-frame reproject + suppression in
# the light sync) is specified in docs/MATERIAL-PARAMETERS.md,
# not probed here.
add_executable(material_harness
    tools/material_harness.cpp)
target_include_directories(material_harness PRIVATE include)
target_link_libraries(material_harness PRIVATE linkpoint_base_stub_obj)

# Water fog (mirror cycle 32, E-4): camera-under-water detection +
# the water-fog pass on objects in include/linkpoint_base.h (the
# "Water fog" section). The pure functions (camera_under_water /
# modified_density / ks / view_no_clip / apply / resolve) are
# computed by the stub for real and are checked against the Android
# session-247 goldens (WaterFogTest 14/14, delta 0.002); there is
# no session function in this section (D-FOG-L1), so there is no
# session-honesty section in the harness. Same standing as the
# other harnesses: a LINK CHECK ONLY. No live fog leg is claimed
# (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
# consumption (Filament alpha/blend + masked-lit materials +
# per-frame refog equivalent) is specified in
# docs/E4-WATER-FOG-PARAMETERS.md, not probed here.
add_executable(e4_water_fog_harness
    tools/e4_water_fog_harness.cpp)
target_include_directories(e4_water_fog_harness PRIVATE include)
target_link_libraries(e4_water_fog_harness PRIVATE linkpoint_base_stub_obj)

# Director (mirror cycle 33, U-66): the keyframed machinima camera in
# include/linkpoint_base.h (the "Director" section). The pure functions
# (catmull_rom / nlerp / sample_at / segment_length / total_duration /
# segment_count / mean_speed / is_stop_segment / validate / pace_* /
# lock_* / format_* / frame_index / frame_presentation / look_at* /
# roll_of / with_roll / forward / orbit_* / track_to_text /
# track_from_text) are computed by the stub for real and are checked
# against the trunk goldens (DirectorTest / DirectorPlaybackTest, the
# trunk's tolerances); the session functions (set_track /
# get/set_track_text / play / stop / end_for_teleport / scrub_to /
# resume / set_live_lock / tick / frame_index_at / resolve_lock) fail
# honestly with LP_NOT_LINKED, playback_state echoes IDLE and
# track_time echoes 0.0. Same standing as the other harnesses: a LINK
# CHECK ONLY. No live Director leg is claimed (no .so, no Qt 6, no
# Filament 3D view yet). The Qt 6 consumption (timeline dock panel,
# keyframe capture/apply, playback controls, per-account
# 'linkpoint-director' v1 file under ~/.config/linkpoint/, recorder UI
# seam, format bars + rule-of-thirds overlay, undo/redo 100 steps) is
# specified in docs/U66-DIRECTOR-PARAMETERS.md, not probed here.
add_executable(director_harness
    tools/director_harness.cpp)
target_include_directories(director_harness PRIVATE include)
target_link_libraries(director_harness PRIVATE linkpoint_base_stub_obj)

# Automated bug / log reporting harness (no Qt) ---------------------
# Mirror cycle 34 (Joe's order, Dec 1, 2026): the diagnostics
# surface in include/linkpoint_base.h (the "Automated bug / log
# reporting" section). The pure function (lp_diagnostics_redact)
# is computed by the stub for real and is checked against the
# core DiagnosticsTest vectors verbatim; the session functions
# (capture / pending_* / restore_pending / flush / flush_state /
# endpoint_* / auto_send_* / log_add / log_tail_*) fail honestly
# with LP_NOT_LINKED, the getters echoing the defaults (endpoint
# URL, auto-send ON, counts 0). The ring wrap, LpLog line format,
# bug-reports/ layout, settings defaults, flush points and
# crash-handler chain are harness-local reference models,
# labelled as models in the harness. Same standing as the other
# harnesses: a LINK CHECK ONLY. No live reporting leg is claimed
# (no .so, no Qt 6, and the Vercel endpoint is not deployed yet
# — reports stay queued on-device). The Qt 6 consumption
# (signal handlers + std::set_terminate, Settings toggle +
# endpoint override, Help/About "Send bug report now", the
# bug-reports/ folder under ~/.local/share/linkpoint) is
# specified in docs/DIAGNOSTICS-PARAMETERS.md, not probed here.
add_executable(diagnostics_harness
    tools/diagnostics_harness.cpp)
target_include_directories(diagnostics_harness PRIVATE include)
target_link_libraries(diagnostics_harness PRIVATE linkpoint_base_stub_obj)

# Diagnostics auto-upload context-gate harness (no Qt) --------------
# Mirror cycle 176 (Dec 5, 2026): Android 98b61e9e "fix(diagnostics):
# never auto-upload bug reports without an Android context" — the
# shouldAutoUpload() gate (context && auto-send && valid endpoint
# && non-blank key) over the four automatic flush sites, the nine
# flush-site classification, and the noAndroidContextNeverAutoUploads
# regression replayed as a harness-local model. The two pure helpers
# (lp_diagnostics_should_auto_upload, lp_diagnostics_flush_site_is_
# automatic) are computed by the stub for real; the session verbs
# still fail honestly LP_NOT_LINKED (no .so, no Qt 6, no live leg).
add_executable(diagnostics_autoupload_harness
    tools/diagnostics_autoupload_harness.cpp)
target_include_directories(diagnostics_autoupload_harness PRIVATE include)
target_link_libraries(diagnostics_autoupload_harness PRIVATE linkpoint_base_stub_obj)

# 3D rendering backend selector harness (no Qt) --------------------
# Mirror cycle 177 (Dec 5, 2026): the backend selector + probe +
# auto-fallback + engine re-init contract in
# include/linkpoint_base.h (the "Render backend selector"
# section). The pure helpers (backend key/label/summary
# lookups, GLES version decode, detected/engine labels,
# GPU-skinning rule, banner predicate, pre-flight
# evaluation, init-failure status builder, local-light
# budgeter score/eligibility/reach/select) are computed
# by the stub FOR REAL from RenderBackendProbe.kt /
# WorldRenderEngine.kt / SharedSceneCuller.kt at Android
# 24c0ee3 and are checked against the trunk's own test
# vectors (GlesEngineTest + FilamentSharedCoreTest);
# the session verbs (get/set/status/dismiss/create/
# re-init) fail honestly with LP_NOT_LINKED (no .so, no
# Qt 6, no live leg). The Qt 6 consumption (Preferences
# -> Graphics -> 3D Render Engine, status card, fallback
# banner, keyed viewport re-init) is specified in
# docs/RENDER-BACKEND-PARAMETERS.md, not probed here.
add_executable(render_backend_harness
    tools/render_backend_harness.cpp)
target_include_directories(render_backend_harness PRIVATE include)
target_link_libraries(render_backend_harness PRIVATE linkpoint_base_stub_obj)

# Aurora geometry / rendering parity harness (no Qt) --------------
# Mirror cycle 178 (Dec 5, 2026): the PR #21 geometry rules in
# include/linkpoint_base.h (the "Aurora geometry / rendering
# parity — PR #21" section). The pure helpers (circular-path
# radiusOffset/skew/shear/circle2 alternation/closedRing/cap
# rules, flexi normal recompute from deformed triangles,
# inverse-transpose normal transform, mat4 multiply,
# unknown-joint skinning fallback) are computed by the stub
# FOR REAL from the trunk diffs at Android e278af37 +
# 7b8b9b7e (merge 81ff505b) and are checked against the
# trunk's own test vectors (PrimVolumeTest circle2 /
# radiusOffset / skew / cut-sphere caps, RiggedMeshTest
# unknown-joint golden 0.7 / -0.1 / pelvis[14]+0.05,
# ViewerParityTest flexi normals differ + unit length);
# the prim-mesh session verbs (build/destroy/face_count/
# bounds) fail honestly with LP_NOT_LINKED. The GLES
# shaders are NOT copied (Android/OpenGL-specific); the
# inverse-transpose travels as pure math and the Filament
# material applies it. Same standing as the other
# harnesses: a LINK CHECK ONLY. No live geometry leg is
# claimed (no .so, no Qt 6, no Filament 3D view yet). The
# Qt 6 consumption (Filament material normal path, water
# surface rule on deformed normals, no new XDG file) is
# specified in docs/PR21-GEOMETRY-PARAMETERS.md, not
# probed here.
add_executable(pr21_geometry_harness
    tools/pr21_geometry_harness.cpp)
target_include_directories(pr21_geometry_harness PRIVATE include)
target_link_libraries(pr21_geometry_harness PRIVATE linkpoint_base_stub_obj)

# pr22_inventory_harness — mirror cycle 179 (Dec 5, 2026): PR #22
# inventory consistency/mutations in include/linkpoint_base.h
# (the "PR #22 inventory consistency / mutations" section).
# The pure helpers (strict UUID parse, fabricated-id
# detection, type-name tables, default type, asset-id
# resolution, created-id validation, sync-create guard,
# fetch parent rule, stale-descendant purge, delete packet
# order, load retry rule) are computed by the stub FOR REAL
# from ViewerSession.kt / AisClient.kt /
# UdpInventoryDataSource.kt / InfoScreens.kt at Android
# e70ddb41 and are checked against the trunk test vectors
# (AisClientTest, InventoryMutationsSessionTest,
# InventoryRepositoryTest). The session verbs
# (lp_inventory_fetch_folder, lp_inventory_copy_folder,
# lp_inventory_save_outfit) return LP_NOT_LINKED: a LINK
# CHECK ONLY. No live inventory leg is claimed (no .so, no
# Qt 6, no Filament 3D view yet). The Qt 6 consumption
# (InventoryScreen Retry button, keyboard-first
# Tab/Enter/Esc, resizable window, XDG config) is specified
# in docs/PR22-INVENTORY-PARAMETERS.md, not probed here.
add_executable(pr22_inventory_harness
    tools/pr22_inventory_harness.cpp)
target_include_directories(pr22_inventory_harness PRIVATE include)
target_link_libraries(pr22_inventory_harness PRIVATE linkpoint_base_stub_obj)

# pr23_local_region_harness — mirror cycle 180 (Dec 5, 2026): PR #23
# on-device local region simulator in include/linkpoint_base.h
# (the "PR #23: on-device local region simulator" section).
# The pure helpers (name normalisation, private-LAN test, URL
# building, legacy-key migration, invite-code shape, movement
# math, avatar local-id, region handle, chat cap, scene
# objects, inventory skeleton) are computed by the stub FOR
# REAL from LocalGridServer.kt / LocalGridService.kt /
# Login.kt / XmlRpc.kt / Prefs.kt at Android b9b7629c and
# are checked against the trunk test vectors
# (LocalGridServerTest, LoginTest). The session verbs
# (lp_local_region_start, lp_local_region_stop,
# lp_local_region_status) return LP_NOT_LINKED: a LINK
# CHECK ONLY. No live simulator leg is claimed (no .so, no
# Qt 6, no Filament 3D view yet). The Qt 6 consumption
# (settings panel, keyboard-first Tab/Enter/Esc, resizable
# window, XDG config, systemd user unit / tray indicator)
# is specified in docs/PR23-LOCAL-REGION-PARAMETERS.md,
# not probed here.
add_executable(pr23_local_region_harness
    tools/pr23_local_region_harness.cpp)
target_include_directories(pr23_local_region_harness PRIVATE include)
target_link_libraries(pr23_local_region_harness PRIVATE linkpoint_base_stub_obj)

# Layout packs + theme support harness (no Qt) ---------------------
# Mirror cycle 35 (Dec 1, 2026): the layout-packs + theme surface
# in include/linkpoint_base.h (the "Layout packs + theme support"
# section). The pure functions (contrast math, catalogue lookups,
# palette tokens) are computed by the stub FOR REAL from
# ColorContrast.kt / LayoutPacks.kt / Palettes.kt at Android
# 4c7ea6f7 and are checked against Python float64 goldens from
# the same trunk sources, including the full 24x24 token table
# (FNV-1a 64) and the 216-combination WCAG matrix replayed
# through a labelled local model of Theme.kt's scheme builder;
# the session functions (layout_get/set, palette_get/set,
# selection_json, reset_defaults) fail honestly with
# LP_NOT_LINKED, the getters echoing the defaults
# (modern_glass / ink). Same standing as the other harnesses:
# a LINK CHECK ONLY. No live theme leg is claimed (no .so, no
# Qt 6, no Filament 3D view yet). The Qt 6 consumption
# (Appearance picker, per-install theme.json v1 under
# ~/.config/linkpoint/, QPalette mapping of the 32 M3 slots,
# corner/font application, LCARS void handling) is specified
# in docs/LAYOUT-THEME-PARAMETERS.md, not probed here.
add_executable(layout_theme_harness
    tools/layout_theme_harness.cpp)
target_include_directories(layout_theme_harness PRIVATE include)
target_link_libraries(layout_theme_harness PRIVATE linkpoint_base_stub_obj)

# d206_palette_harness — mirror cycle 157 (Dec 5, 2026):
# design D206 port (W1) from Linkpoint-Android remote main
# d8dc1da7 (Palettes.kt +8/-8, ThemeAndLayoutTest.kt +52/-0):
# warn/sec2/info lifted together on 7 palettes so raw
# warn-on-surf2 reaches >= 4.55:1, plus the D127
# aero/solarpunk pri escapes (pri darkened, onpri white).
# 25 token values pinned + both contrast bars + the
# onwarn gap (no onwarn token in PaletteDef, none
# invented). Same standing as the other harnesses: a LINK
# CHECK ONLY. No live leg is claimed (no .so, no Qt 6).
add_executable(d206_palette_harness
    tools/d206_palette_harness.cpp)
target_include_directories(d206_palette_harness PRIVATE include)
target_link_libraries(d206_palette_harness PRIVATE linkpoint_base_stub_obj)

# d220_palette_harness — mirror cycle 234 (Dec 6, 2026):
# design D220 port (W11) from Linkpoint-Android remote main
# 9e8e10e9 "feat(theme): mint the 11 D220 palette presets
# (41 Ktheme palettes)": cobalt, gold, lcars_tng, metro_cyan,
# metro_zune, stargate_atlantis, stargate_sg1, material_design,
# material_design_dark, liquid_glass, liquid_glass_dark —
# token values verbatim from design palettes.js mkPal,
# families per the design FAMILIES table (s500 correction),
# M3 seeds pinned as deliberate baselines (leak check
# carves exactly those two keys out), groups 11/9/12/9,
# metro renamed "Windows Phone Metro", forest/royalb/
# slateg families corrected. 253 token values pinned +
# catalogue shape + WCAG AA bars + group counts. Same
# standing as the other harnesses: a LINK CHECK ONLY. No
# live leg is claimed (no .so, no Qt 6).
add_executable(d220_palette_harness
    tools/d220_palette_harness.cpp)
target_include_directories(d220_palette_harness PRIVATE include)
target_link_libraries(d220_palette_harness PRIVATE linkpoint_base_stub_obj)

# c337_theme_harness — mirror cycle 337 (Dec 8, 2026):
# theme data from Linkpoint-Android remote commit a60b1d1c
# "feat(viewer): add new UI layout packs and movement
# preferences" (v2.0.0.106 "Linkpoint 2.0.4" live): 10 new
# palettes (pipboy_green, pipboy_amber, pipboy_blue,
# pipboy_white, synthwave, cyber_ice, lcars_picard,
# stargate_destiny, pipboy_manual, liquid_sky) + 4 new
# layout packs (pipboy, stargate, liquid_glass,
# m3_expressive) — token values + pack geometry verbatim
# from Palettes.kt / LayoutPacks.kt at a60b1d1c, families
# per the trunk's full 51-key FAMILIES table, groups
# 16/12/12/11, 6 FEATURED_COMBOS resolve. 230 token values
# pinned + catalogue shape + WCAG AA bars + group counts.
# THEME DATA ONLY — the rest of a60b1d1c is queued for
# cycles 338+. Same standing as the other harnesses: a
# LINK CHECK ONLY. No live leg is claimed (no .so, no Qt 6).
add_executable(c337_theme_harness
    tools/c337_theme_harness.cpp)
target_include_directories(c337_theme_harness PRIVATE include)
target_link_libraries(c337_theme_harness PRIVATE linkpoint_base_stub_obj)

# HUD attachments harness (no Qt) -----------------------------------
# HUD expansion cycle (Dec 1, 2026): the HUD surface in
# include/linkpoint_base.h (the "HUD attachments" section),
# per the cross-platform HUD contract (Lumiya behaviour).
# The pure functions (nibble-swap decode, classification,
# point defaults, scale clamp, name rule, §5 fit, §4 axis
# map / aspect, §6 touch conversion, SurfaceInfo build) are
# computed by the stub for real and are checked against the
# contract vectors; the 9 session functions (worn_count /
# worn_at, displayed_get / displayed_select /
# display_state_get / display_set_view, show_get / show_set,
# touch_send) fail honestly with LP_NOT_LINKED, the getters
# echoing the defaults (toggle ON, none displayed, offsets
# 0, scale 1.0) and touch_send filling the SurfaceInfo it
# would send. Same standing as the other harnesses: a LINK
# CHECK ONLY. No live HUD leg is claimed (no .so, no Qt 6,
# no Filament 3D view yet). The Qt 6 consumption (overlay
# pass after the world pass with depth-clear-only
# semantics, HudSafeRect as render inset, XDG persistence,
# keyboard-first chooser / pan / zoom) is specified in
# docs/HUD-PARAMETERS.md, not probed here.
add_executable(hud_harness
    tools/hud_harness.cpp)
target_include_directories(hud_harness PRIVATE include)
target_link_libraries(hud_harness PRIVATE linkpoint_base_stub_obj)

# Filament 1.81 upgrade harness (no Qt) -----------------------------
# Mirror cycle 36 (Dec 1, 2026): the Filament 1.81 surface in
# include/linkpoint_base.h (the "Filament 1.81 upgrade"
# section). The three pure helpers (version string, material
# version, loadable predicate) are computed by the stub FOR
# REAL from the pinned constants and pin the
# incompatibility rule — material version 53 (1.53.4's matc
# output) is NOT loadable under a 1.81 runtime. Same
# standing as the other harnesses: a LINK CHECK ONLY. No
# live renderer leg is claimed (no .so, no Qt 6, no
# Filament 3D view yet). The Qt 6 consumption (Engine
# creation on Vulkan, SwapChain teardown via
# Engine::destroy, per-face cubemap upload, v81 material
# load) is specified in docs/FILAMENT-PARAMETERS.md, not
# probed here.
add_executable(filament_harness
    tools/filament_harness.cpp)
target_include_directories(filament_harness PRIVATE include)
target_link_libraries(filament_harness PRIVATE linkpoint_base_stub_obj)

# Script dialogs harness (no Qt) ------------------------------------
# Mirror cycle 37 (Dec 1, 2026): the script-dialog surface in
# include/linkpoint_base.h (the "Script dialogs" section). The
# pure functions (decode, reply build, marker helpers) are
# computed by the stub FOR REAL from the wire bytes; the queue
# verbs fail honestly as LP_NOT_LINKED (no session). Same
# standing as the other harnesses: a LINK CHECK ONLY. No live
# dialog leg is claimed (no .so, no Qt 6, no live session yet).
# The Qt 6 consumption (ScriptDialogCard, queue display, text
# field + Submit) is specified in
# docs/SCRIPT-DIALOGS-PARAMETERS.md, not probed here.
add_executable(script_dialogs_harness
    tools/script_dialogs_harness.cpp)
target_include_directories(script_dialogs_harness PRIVATE include)
target_link_libraries(script_dialogs_harness PRIVATE linkpoint_base_stub_obj)

# PBR water glint + underwater-variant harness (no Qt) --------------
# Mirror cycle 37 (Dec 1, 2026): the glint / underwater surface
# in include/linkpoint_base.h (the "PBR water glint + underwater
# surface variant" section). The pure functions (roughness,
# probe lod, cubemap levels, specular, flattened normal, GGX
# CPU reference, the two per-sync resolvers) are computed by the
# stub FOR REAL from the pinned formulas. Same standing as the
# other harnesses: a LINK CHECK ONLY. No live water leg is
# claimed (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
# consumption (glint uniforms, probe-mip sample, underwater
# material swap) is specified in
# docs/E4-GLINT-UNDERWATER-PARAMETERS.md, not probed here.
add_executable(water_glint_harness
    tools/water_glint_harness.cpp)
target_include_directories(water_glint_harness PRIVATE include)
target_link_libraries(water_glint_harness PRIVATE linkpoint_base_stub_obj)

# Sun shadows harness (no Qt) ---------------------------------------
# Mirror cycle 39 (Dec 1, 2026): the sun-shadow surface in
# include/linkpoint_base.h (the "Sun shadows" section). The pure
# functions (split resolver, BlurHappySize, gate, split count,
# options resolver, hysteresis predicate, defaults filler) are
# computed by the stub FOR REAL from the viewer formula; the
# session functions (sync, set/get detail) fail honestly as
# LP_NOT_LINKED (no session). Same standing as the other
# harnesses: a LINK CHECK ONLY. No live sun-shadow leg is
# claimed (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
# consumption (Settings Shadows section, per-sync apply,
# caster/receiver rules) is specified in
# docs/E7-SUN-SHADOWS-PARAMETERS.md, not probed here.
add_executable(sun_shadow_harness
    tools/sun_shadow_harness.cpp)
target_include_directories(sun_shadow_harness PRIVATE include)
target_link_libraries(sun_shadow_harness PRIVATE linkpoint_base_stub_obj)

# Session-scope harness (no Qt) --------------------------------------
# Mirror cycle 42 (Dec 1, 2026): the session-scope contract in
# include/linkpoint_base.h (the "Session scope" section). There is
# deliberately NO lp_session_scope_* symbol — the scope is an internal
# detail of the export's session construction, so the stub needs no
# extension and this harness checks the contract's observable shape
# using the existing session verbs (lp_login fails honestly
# base_not_linked, lp_logout safe with no session) plus a
# harness-local lifecycle model (fresh scope id per login, cancelled
# on logout, never reused). Same standing as the other harnesses: a
# LINK CHECK ONLY. No live scope leg is claimed (no .so, no Qt 6).
# The Qt 6 consumption (SessionController login/logout, scope tied to
# session not window) is specified in
# docs/SESSION-SCOPE-PARAMETERS.md, not probed here.
add_executable(scope_harness
    tools/scope_harness.cpp)
target_include_directories(scope_harness PRIVATE include)
target_link_libraries(scope_harness PRIVATE linkpoint_base_stub_obj)

# Accessibility pack (U-74, design §14; mirror cycle 43): the
# five-field `# linkpoint-accessibility-settings v1` format, the
# Okabe-Ito cue-swap, the shell-side remap rules, the spec §8
# capability table, and the two counted session verbs
# lp_accessibility_get_settings / lp_accessibility_set_settings
# (+2, PROPOSED-ONLY). Pure helpers are computed for real by the
# stub; the session verbs fail honestly (LP_NOT_LINKED; the
# getter echoes the default serialisation). Same standing as the
# other harnesses: a LINK CHECK ONLY. No live leg is claimed (no
# .so, no Qt 6). The Qt 6 consumption (Settings ACCESSIBILITY
# pane, remap editor, cue-swap hosts, persistence file) is
# specified in docs/U74-ACCESSIBILITY-PARAMETERS.md, not probed
# here.
add_executable(accessibility_harness
    tools/accessibility_harness.cpp)
target_include_directories(accessibility_harness PRIVATE include)
target_link_libraries(accessibility_harness PRIVATE linkpoint_base_stub_obj)

# Live minimap + waypoints (U-79, design §14; mirror cycle 44):
# the zoom spans, north-up projection, bearing + distance,
# direction word, edge clamp, region-handle math, 4 m arrival
# rule, 10 m altitude-mark threshold, the `# linkpoint-waypoint
# v1` per-account file format, and the four counted session
# verbs lp_minimap_capabilities_json /
# lp_minimap_waypoint_set / lp_minimap_waypoint_clear /
# lp_minimap_waypoint_teleport (+4, PROPOSED-ONLY — the C-ABI
# claim freezes the count). Pure helpers are computed for real
# by the stub; the session verbs fail honestly (LP_NOT_LINKED;
# the capabilities getter echoes the all-false JSON). Same
# standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6). The Qt 6 consumption (M2
# strip in the MAP tab, M3 overlay as specified-not-built,
# marker-kind table, waypoint set paths, persistence file,
# text-mode MARKERS section) is specified in
# docs/U79-MINIMAP-WAYPOINTS-PARAMETERS.md, not probed here.
add_executable(u79_minimap_harness
    tools/u79_minimap_harness.cpp)
target_include_directories(u79_minimap_harness PRIVATE include)
target_link_libraries(u79_minimap_harness PRIVATE linkpoint_base_stub_obj)

# Glow / bloom (E-5, design §6; mirror cycle 45): the twelve
# `RenderGlow*` viewer defaults, the pure viewer formulas
# (buffer resolution, kernel pass count, blur delta, extract
# luminance / warmth / alpha), the Filament resolver
# lp_glow_resolve_bloom (strength 0.325 / resolution 512 /
# levels 4 / threshold true / blend ADD), and the two counted
# session verbs lp_glow_get_settings /
# lp_glow_set_settings (+2, PROPOSED-ONLY — the C-ABI claim
# freezes the count). Pure helpers are computed for real by
# the stub; the session verbs fail honestly (LP_NOT_LINKED;
# the getter echoes the twelve viewer defaults). Same
# standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6). The Qt 6 consumption
# (Filament View.setBloomOptions + LINEAR tone mapping +
# post-processing gate, Settings Graphics pane, XDG config)
# is specified in docs/E5-GLOW-BLOOM-PARAMETERS.md, not
# probed here.
add_executable(glow_harness
    tools/glow_harness.cpp)
target_include_directories(glow_harness PRIVATE include)
target_link_libraries(glow_harness PRIVATE linkpoint_base_stub_obj)

# Area Search + permanent derender (U-51, design §14; mirror
# cycle 50): ObjectProperties (the ObjectPropertiesFamily reply,
# field for field — NO creator field), AreaQuery with the
# defaults rootOnly = true / includeAvatars = includeAttachments
# = false, the structural-candidates-first search (a
# no-property-filter search fetches NOTHING for the region),
# the TWO hiding mechanisms (session-only temporary derender
# keyed by OBJECT instance UUID + the permanent Asset Blacklist
# keyed by ASSET UUID, `# linkpoint-asset-blacklist v1`, one
# asset UUID per line, sorted), isHidden as the Pass-1
# draw-loop predicate, the 15 s properties timeout and the 762
# in-flight cap, and the twelve counted session verbs
# lp_properties_request / lp_area_search / lp_derender /
# lp_underender / lp_is_derendered / lp_blacklist_asset /
# lp_unblacklist_asset / lp_is_blacklisted / lp_is_hidden /
# lp_blacklist_load / lp_blacklist_text / lp_blacklist_list
# (+12, PROPOSED-ONLY — the C-ABI claim freezes the count).
# Pure helpers are computed for real by the stub (query
# defaults, the blacklist line-format round-trip); the session
# verbs fail honestly (LP_NOT_LINKED; the getters echo the
# defined empty form). Same standing as the other harnesses: a
# LINK CHECK ONLY. No live leg is claimed (no .so, no Qt 6).
# The Qt 6 consumption (search floater, Asset Blacklist
# manager, teleport-to / derender / blacklist actions, the
# XDG per-account blacklist file) is specified in
# docs/U51-AREA-SEARCH-PARAMETERS.md, not probed here.
add_executable(u51_area_search_harness
    tools/u51_area_search_harness.cpp)
target_include_directories(u51_area_search_harness PRIVATE include)
target_link_libraries(u51_area_search_harness PRIVATE linkpoint_base_stub_obj)

# Animation Override (U-52, design §14; mirror cycle 52):
# the 26-state AoSet model (steps + tracks + groups, the
# LLSD-XML serial form as opaque text), the AoEngine state
# machine (enable/disable, signal diff, effective playlist,
# tracks, Always reassert, cycle, sit cover-up + smart-sit
# back-off, TYPE overlay, transient pass-through), the
# built-in UUID table pinned from the official viewer
# llanimationstates.cpp @ cf586871, and the ten counted
# session verbs lp_ao_enable / lp_ao_disable /
# lp_ao_select_set / lp_ao_update_state / lp_ao_cycle_next /
# lp_ao_cycle_previous / lp_ao_reassert_always /
# lp_ao_effective_playlist / lp_ao_set_text /
# lp_ao_load_set_text (+10, PROPOSED-ONLY — the C-ABI
# claim freezes the count). Pure helpers are computed for
# real by the stub (the 37-entry UUID table, the remap/name
# lookups, the transient + cleanup sets, the folder-name
# encodings); the session verbs fail honestly (LP_NOT_LINKED;
# lp_ao_set_text echoes the defined empty form). Same
# standing as the other harnesses: a LINK CHECK ONLY. No
# live leg is claimed (no .so, no Qt 6). The Qt 6
# consumption (AO set picker, per-account set file, keyboard-
# first enable/disable + cycle controls, effective-playlist
# display) is specified in
# docs/U52-ANIMATION-OVERRIDE-PARAMETERS.md, not probed here.
add_executable(ao_harness
    tools/ao_harness.cpp)
target_include_directories(ao_harness PRIVATE include)
target_link_libraries(ao_harness PRIVATE linkpoint_base_stub_obj)

# photo_studio_harness — U-53 Photo studio / poser (mirror cycle 53):
# the poser override map (bone-by-bone deltas, interpolation,
# mirror/clone/swap, undo/redo, T-pose, LLSD save/load in the
# `linkpoint-pose` v1 record form) + the photo-tools settings model
# (DoF / lens flare / vignette / motion blur / B&W / shadow
# distance). Pure helpers are computed for real by the stub
# (interpolation factor + snap, mirror reflection, rotation-delta
# math, photo defaults + validation); the 26 counted session verbs
# fail honestly (LP_NOT_LINKED; the text getters echo their defined
# empty forms, lp_poser_save_pose_text the exact empty LLSD record).
# Same standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6). The Qt 6 consumption (bone
# picker, pose save/load under ~/.config/linkpoint/poses/, presets,
# keyboard-first controls; Filament post-processing consumption of
# the photo-tools settings incl. the custom motion-blur material
# note) is specified in docs/U53-PHOTO-STUDIO-PARAMETERS.md, not
# probed here.
add_executable(photo_studio_harness
    tools/photo_studio_harness.cpp)
target_include_directories(photo_studio_harness PRIVATE include)
target_link_libraries(photo_studio_harness PRIVATE linkpoint_base_stub_obj)

# e6_ambient_harness — E-6 SH ambient / cloud shadow on objects
# (mirror cycle 54): the split — EnvSample.ambientColor is the RAW
# sky ambient by day (moonAmbient by night) feeding
# Lighting.ambient → IBL intensity + reflections fingerprint, while
# SkyState.sunAmbient keeps the C++ cloud-shadow raise as the
# WATER-ambient input only (uSurfaceAmbient, incl. the underwater
# variant); the SH irradiance colours carry no ambient term. The
# raise helper is pure and computed for real by the stub (the trunk
# golden 0.25 @ cloudShadow 0.5 → 0.4375); the 4 counted session
# verbs fail honestly (base_not_linked; the stub fills black scene
# + sun ambient, the fixed mMoonAmbient, cloudShadow 0, sun_up 0).
# The session-260 remainder decision (diffuse IBL =
# (1-s)·amblit + s²·probe) is recorded in
# docs/E6-SH-AMBIENT-PARAMETERS.md; the amblit RESOLVER is probed
# by amblit_harness (mirror cycle 57) and the material-wiring
# uniform binding is the follow-up. Same standing as the other
# harnesses: a LINK CHECK ONLY. No live leg is claimed (no .so, no
# Qt 6). The Qt 6 consumption (one directional-light/IBL feed from
# the raw scene ambient, water ambient from the raised sunAmbient,
# SH colours carry no ambient term) is specified in
# docs/E6-SH-AMBIENT-PARAMETERS.md, not probed here.
add_executable(e6_ambient_harness
    tools/e6_ambient_harness.cpp)
target_include_directories(e6_ambient_harness PRIVATE include)
target_link_libraries(e6_ambient_harness PRIVATE linkpoint_base_stub_obj)

# amblit_harness — analytic amblit term, E-6 remainder (mirror
# cycle 57): the pure resolver (tmpAmbient / amblitRaw /
# ambientLightingFactor / amblitGreyPerFrame + classic RGB /
# probeMixWeights / mixAmblitProbe / probeScaleForAsset /
# resolveBind + srgbToLinear) computed for real by the stub,
# pinning the trunk's AmblitTest vectors at 1e-12 (double — float
# cannot carry the pins), plus the Filament-expression contract
# constants (0.9 / 0.57 / sky_ambient_scale 1.5 / probe auto-adjust
# 1.0 / luminance weights) and the s² IndirectLight weight +
# postLightingColor additive rule (ACCUMULATING, never overwriting)
# as header contract, not code. Deliberately NO material/renderer
# symbol, NO emissive symbol, NO ambientOcclusion symbol — the
# wiring (uAmblitGrey / uAmblitLightDir / uAmblitWeight into
# prim_lit.mat + masked sibling) is the next chunk, not probed
# here. Same standing as the other harnesses: a LINK CHECK ONLY.
# No live leg is claimed (no .so, no Qt 6). The Qt 6 consumption
# (per-frame uniforms, Filament material expression, Linux
# parameters) is specified in docs/AMBLIT-PARAMETERS.md, not
# probed here.
add_executable(amblit_harness
    tools/amblit_harness.cpp)
target_include_directories(amblit_harness PRIVATE include)
target_link_libraries(amblit_harness PRIVATE linkpoint_base_stub_obj)

# amblit_wiring_harness — amblit material wiring, E-6 remainder
# (mirror cycle 59): the three pure wiring helpers computed for
# real by the stub (DynamicSH.iblIntensity(ambient, probeScale)
# at the trunk's float pins; the probe-scale-aware fingerprint
# at the 0.002 / 0.01 quanta; the prim_lit.mat fragment-term
# arithmetic + the projector-accumulation rule) plus the four
# session verbs failing honestly (lp_env_sky_probe_scale,
# lp_materials_reamblit, lp_env_indirect_light_update,
# lp_env_reflections_update). The three per-frame uniform NAMES
# (uAmblitGrey / uAmblitLightDir / uAmblitWeight — the
# precomputed 1-s, NOT the raw scale; there is no
# uAmblitProbeScale uniform) are pinned as constants. Same
# standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6). The Qt 6 consumption
# (syncEnvironment cadence, Filament IndirectLight + cubemap
# rebuilds, Linux parameters) is specified in
# docs/AMBLIT-PARAMETERS.md, not probed here.
add_executable(amblit_wiring_harness
    tools/amblit_wiring_harness.cpp)
target_include_directories(amblit_wiring_harness PRIVATE include)
target_link_libraries(amblit_wiring_harness PRIVATE linkpoint_base_stub_obj)

# u54_chat_history_harness — U-54 Cross-device chat history (mirror
# cycle 55): the C ABI conversation-id rule, row shape + validation,
# dedup/merge windows as named constants, pacing/backoff constants,
# CSV archive format (quote + row serialisation + header + archive
# name) and the eleven session verbs, against the labelled stub.
# Same standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6). The Qt 6 consumption (history
# view, archive file under XDG config, caps-absent empty state,
# muted/consent gating) is specified in
# docs/U54-CHAT-HISTORY-PARAMETERS.md, not probed here.
add_executable(u54_chat_history_harness
    tools/u54_chat_history_harness.cpp)
target_include_directories(u54_chat_history_harness PRIVATE include)
target_link_libraries(u54_chat_history_harness PRIVATE linkpoint_base_stub_obj)

# u55_game_control_harness — U-55 Game controller / joystick support
# (mirror cycle 56): the constants + 32-bit AgentControl table
# (ALWAYS_RUN deleted — it is NUDGE_AT_POS, bit 19), modes/wire
# values, semantic slot counts, canonical axes/buttons, calibration,
# trigger fan-out/merge, run hysteresis, the verbatim default mode
# mappings, the seventeen session verbs, and the SHELL-LOCAL rumble
# triggers + per-action toggles, against the labelled stub.
# Same standing as the other harnesses: a LINK CHECK ONLY. No live
# leg is claimed (no .so, no Qt 6, no physical controller in this
# VM). The Qt 6 consumption (evdev/SDL-style gamepad source, settings
# UI, per-account persistence under XDG config, rumble mapping,
# caps-absent/region-disabled behaviour) is specified in
# docs/U55-GAME-CONTROL-PARAMETERS.md, not probed here.
add_executable(u55_game_control_harness
    tools/u55_game_control_harness.cpp)
target_include_directories(u55_game_control_harness PRIVATE include)
target_link_libraries(u55_game_control_harness PRIVATE linkpoint_base_stub_obj)

# material_editor_harness — live material editor state model, Phase 4
# (mirror cycle 60): the sDefault fill, the blank-sentinel / nil-UUID
# constants, the transparency<->alpha helpers, resolveEditorState
# (no-material / nil / blank / base-only / override / override-no-base),
# applyEdit (dirty bit + value, non-editable no-op, transparency
# sharing the BASE_COLOR bit, base-colour edit keeping alpha, texture
# clear/set, double-sided + alpha mode + cutoff accumulation,
# transforms surviving the merge, factor clamping, multiple-edit
# accumulation), buildOverrideDocument (the dirty gate), and the
# single session verb lp_commit_face_material_edit failing honestly
# (base_not_linked), against the labelled stub. Same standing as the
# other harnesses: a LINK CHECK ONLY. No live leg is claimed (no .so,
# no Qt 6, no selection model). The Qt 6 consumption (the
# live_material_editor floater, keyboard-first Tab/Enter/Esc,
# resizable desktop window, XDG geometry) is specified in
# docs/MATERIAL-EDITOR-PARAMETERS.md, not probed here.
add_executable(material_editor_harness
    tools/material_editor_harness.cpp)
target_include_directories(material_editor_harness PRIVATE include)
target_link_libraries(material_editor_harness PRIVATE linkpoint_base_stub_obj)

# u56_viewer_mode_harness — simplified / onboarding mode (U-56,
# mirror cycle 61): the ViewerMode parse (fail-open to Extended),
# fresh-install default (Simplified), per-mode defaults bundle
# (far 64/128, first-person avatar visible, Scenegate-faithful
# camera offsets/scales), the `linkpoint-viewer-mode v1`
# serialize/parse round-trip + corrupt-file behaviour, the
# agentUpdate far 64/128/64 flips, the first-run clear-on-login
# model, first_login vs first-run separation, and the seven
# session verbs failing honestly (base_not_linked) against the
# labelled stub. Same standing as the other harnesses: a LINK
# CHECK ONLY. No live leg is claimed (no .so, no Qt 6). The Qt 6
# consumption (the menu/XUI trim, keyboard-first Tab/Enter/Esc,
# resizable desktop window, XDG per-account file) is specified
# in docs/U56-SIMPLIFIED-MODE-PARAMETERS.md, not probed here.
add_executable(u56_viewer_mode_harness
    tools/u56_viewer_mode_harness.cpp)
target_include_directories(u56_viewer_mode_harness PRIVATE include)
target_link_libraries(u56_viewer_mode_harness PRIVATE linkpoint_base_stub_obj)

# u57_render_harness — render-others-as / avatar complexity (U-57,
# mirror cycle 62): the five Catznip Render-Others-As modes
# (EVERYONE / IMPOSTERS / SILHOUETTES / SELF_AND_EXCEPTIONS /
# ONLY_SELF), the official defaults (mode 0, maxComplexity 0 =
# disabled, maxNonImpostors 12, maxArtMs 4.699), the pure decision
# machinery (isTooComplex / isTooSlow / isVisuallyMuted /
# computeTooSlow / shouldImpostor / updateImpostorRendering /
# decideRender / jellyColor / computeUpdatePeriod /
# shouldNotifyRegion), the `linkpoint-render-exceptions v1`
# parse/serialize, the ARC constants (body part 200, light +500,
# media face +1500, animated-object 15.0 / 1.5 per ktri, mesh LOD
# sizes -> estTris), and the fifteen session verbs failing
# honestly (base_not_linked) against the labelled stub. Same
# standing as the other harnesses: a LINK CHECK ONLY. No live leg
# is claimed (no .so, no Qt 6; OpenSim has no AvatarRenderInfo
# cap, so the loop leg needs a real SL region). The Qt 6
# consumption (the render-mode controls, complexity slider,
# exceptions editor, friends-only toggle, warning-bar line,
# visibility rank; XDG-persisted per-account file; jelly /
# imposter / silhouette draw decisions) is specified in
# docs/U57-RENDER-OTHERS-PARAMETERS.md, not probed here.
add_executable(u57_render_harness
    tools/u57_render_harness.cpp)
target_include_directories(u57_render_harness PRIVATE include)
target_link_libraries(u57_render_harness PRIVATE linkpoint_base_stub_obj)

# object_media_harness — per-face media / ObjectMedia (Phase 5,
# mirror cycle 63): the `x-mv:` version-string parse, the
# strictly-newer application rule, the per-face media texture id
# keep-or-replace rule (stable across re-fetches, null id where a
# face has no media), and the twelve session verbs failing
# honestly (base_not_linked) against the labelled stub. Same
# standing as the other harnesses: a LINK CHECK ONLY. No live leg
# is claimed (no .so, no Qt 6; the cap fetch, pending-cache
# apply, 8/batch cap, 30 s cooldown and region-change clearing
# wait on the .so + a live session against the local OpenSim
# MoapModule). The Qt 6 consumption (the media face list, URL
# display, whitelist view, per-face media texture wiring into
# the Filament material bind; XDG-persisted nothing — media
# state is session-only) is specified in
# docs/OBJECT-MEDIA-PARAMETERS.md, not probed here.
add_executable(object_media_harness
    tools/object_media_harness.cpp)
target_include_directories(object_media_harness PRIVATE include)
target_link_libraries(object_media_harness PRIVATE linkpoint_base_stub_obj)

# media_playback_harness — ObjectMedia playback (Phase 5,
# mirror cycle 67): the pure resolver (nextPowerOfTwo /
# isValidEntrySize / resolveTextureSize / isAutoPlayable /
# effectiveUrl / shouldNavigateOnEntry / resolvePlugin /
# permitsInteract / firstClickShouldInteract / MediaFrame.isValid)
# and the seventeen session verbs failing honestly
# (base_not_linked) against the labelled stub. Same standing as
# the other harnesses: a LINK CHECK ONLY. No live leg is claimed
# (no .so, no Qt 6, no decoder; the frame upload, dirty-rect
# uploads, 30 s prune, per-frame drain, the ObjectMediaNavigate
# cap POST and the autoplay round-trip wait on the .so + a live
# session + a decoder). The Qt 6 consumption (per-frame
# drain-then-upload loop, media-first material bind, playback
# controls, location-change bounce-back, autoplay settings in
# XDG config) is specified in
# docs/MEDIA-PLAYBACK-PARAMETERS.md, not probed here.
add_executable(media_playback_harness
    tools/media_playback_harness.cpp)
target_include_directories(media_playback_harness PRIVATE include)
target_link_libraries(media_playback_harness PRIVATE linkpoint_base_stub_obj)

# voice_signaling_harness — Phase 5 voice signaling (U-10) +
# moderation/processing session half (U-62), mirror cycle 69:
# the pure parts (parcel veto, SDP munging, SLData frames /
# conversions / level curve / inbound parse, grid STUN
# defaults) computed by the stub and checked against the
# Android trunk's VoiceSignalingTest / VoiceSessionTest
# vectors (sessions 270/271, remote af0f1b4a); every stateful
# call (fetch / parcel info / provision / trickle / logout /
# join / leave / controls / region lifecycle) fails honestly
# as LP_NOT_LINKED, except lp_voice_engine_installed (LP_OK,
# 0 — no engine exists here; U-32 is a later chunk). Same
# standing as the other harnesses: a LINK CHECK ONLY. The
# mandatory join order, the live caps legs and the Qt 6
# consumption (voice status in the session UI, processing-
# settings UI, moderation verbs, keyboard-first, resizable
# window, XDG config) are specified in
# docs/VOICE-SIGNALING-PARAMETERS.md, not probed here.
add_executable(voice_signaling_harness
    tools/voice_signaling_harness.cpp)
target_include_directories(voice_signaling_harness PRIVATE include)
target_link_libraries(voice_signaling_harness PRIVATE linkpoint_base_stub_obj)

# u32_voice_engine_harness — U-32 voice media engine (design §6/§14),
# mirror cycle 70: the pure APM resolver (LpVoiceApmConfig +
# lp_voice_apm_* from the U-62 settings by the viewer mapping,
# transcribed from the Android trunk's VoiceApmConfigTest 8/8,
# session 272, remote aee881cb) + the engine-boundary contract
# pins (max-bundle obligation in platform-neutral terms, hardware
# processing off, install point / no-engine joins). The stub
# computes the pure resolver for real; every engine call fails
# honestly as LP_NOT_LINKED — no engine exists here, the
# AndroidVoiceEngine adapter is not written yet either. Same
# standing as the other harnesses: a LINK CHECK ONLY. The Qt 6
# consumption (where the resolver feeds the engine, XDG config,
# keyboard-first, no voice UI yet) is specified in
# docs/U32-VOICE-ENGINE-PARAMETERS.md, not probed here.
add_executable(u32_voice_engine_harness
    tools/u32_voice_engine_harness.cpp)
target_include_directories(u32_voice_engine_harness PRIVATE include)
target_link_libraries(u32_voice_engine_harness PRIVATE linkpoint_base_stub_obj)

# xr_seam_harness — Phase 6 XR spike step 1, the XR seam (design §9 /
# §14 U-33), mirror cycle 71: the pure XrCameraRig resolvers
# (per-eye view / FOV + symmetric projection / project), the
# XrSessionController state machine (legal edges only, illegal
# transition = LP_ILLEGAL_STATE) and the XrRuntimeProbe surface with
# the honest no-runtime stub probe — transcribed from the Android
# trunk's XrCameraRigTest (9 tests) + XrSessionTest (7 tests),
# session 274. The stub computes the pure seam for real; the probe
# answers Absent honestly (no OpenXR runtime on this machine, no
# SDK, no native calls). Same standing as the other harnesses: a
# LINK CHECK ONLY. The Qt 6 consumption (Filament stereo view
# config, keyboard-first, resizable window, XDG config) and the
# live legs are specified in docs/XR-SEAM-PARAMETERS.md, not probed
# here.
add_executable(xr_seam_harness
    tools/xr_seam_harness.cpp)
target_include_directories(xr_seam_harness PRIVATE include)
target_link_libraries(xr_seam_harness PRIVATE linkpoint_base_stub_obj)

# cycle73_harness — mirror cycle 73 (Dec 2, 2026): the U-32 voice
# media engine ADAPTER contract (AndroidWebRtcVoiceEngine.kt,
# remote Android main cb2c91d2) + the AutoBugReporter /
# BugReportModels surface (same landing). Pure pins only — no
# engine/audio symbol exists (no libwebrtc binary on disk) and
# the fingerprint is a real-.so computation (no SHA-256 in the
# stub). Same standing as the other harnesses: a LINK CHECK ONLY.
# The adapter behaviour, the diagnostics divergence table and
# the XR step-2 contract are specified in
# docs/U32-VOICE-ENGINE-PARAMETERS.md,
# docs/DIAGNOSTICS-PARAMETERS.md and docs/XR-SEAM-PARAMETERS.md.
add_executable(cycle73_harness
    tools/cycle73_harness.cpp)
target_include_directories(cycle73_harness PRIVATE include)
target_link_libraries(cycle73_harness PRIVATE linkpoint_base_stub_obj)

# cycle74_harness — mirror cycle 74 (Dec 2, 2026): SLurl link +
# coordinate parsing in the login and teleport flows (Android
# remote main 9fc18230, Merge PR #4). The parser is pure — the
# stub computes it for real, transcribed function-for-function
# from SlurlParser.kt; S1–S4 reproduce the trunk's four
# ToolsTest slurl tests vector-for-vector, S5–S10 pin the
# remaining code paths, the formatters, the known-grid-key
# table, the teleport verb and the login composition. Only
# lp_slurl_teleport is a session verb: it fails honestly as
# LP_NOT_LINKED until the real .so exists. Same standing as
# the other harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (LoginDialog custom-start mode, teleport-confirm dialog,
# .desktop deep-link registration, map/splash destination
# labels) and the live legs are specified in
# docs/SLURL-PARAMETERS.md, not probed here.
add_executable(cycle74_harness
    tools/cycle74_harness.cpp)
target_include_directories(cycle74_harness PRIVATE include)
target_link_libraries(cycle74_harness PRIVATE linkpoint_base_stub_obj)

# cycle75_harness — mirror cycle 75 (Dec 2, 2026): streaming
# cache infrastructure (Android remote main 5de41303). The pure
# cache helpers (bucket weights/limits, formatBytes,
# formatMbBudget, CachingHttp bypass rules + keys, asset keys,
# hashed-file-name format, LRU trim plan, budget slider,
# clamp, streaming/downloads gates) are computed for real
# by the stub, transcribed from the trunk blobs; the session
# verbs fail honestly as LP_NOT_LINKED until the base exports
# the ABI. Same standing as the other harnesses: a LINK CHECK
# ONLY. The Qt 6 consumption (keyboard-first cache settings
# page, XDG cache root) and the live legs are specified in
# docs/CACHE-PARAMETERS.md, not probed here.
add_executable(cycle75_harness
    tools/cycle75_harness.cpp)
target_include_directories(cycle75_harness PRIVATE include)
target_link_libraries(cycle75_harness PRIVATE linkpoint_base_stub_obj)

# cycle76_harness — mirror cycle 76 (Dec 2, 2026): self-update
# (Android remote main 93fcd098). The pure update helpers
# (runFromVersion, installedRun, digest-from-field, asset
# suffix match + select, isUpdateAvailable,
# parseReleaseJson, auto-check throttle, download
# fraction/percent, verify_size, state names, prefs
# defaults, per-platform releases URL) are computed for
# real by the stub, transcribed from the trunk blobs; the
# session verbs fail honestly as LP_NOT_LINKED until the
# base exports the ABI. Same standing as the other
# harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (keyboard-first update dialog + Settings row, XDG cache
# download dir) and the live legs are specified in
# docs/U76-SELF-UPDATE-PARAMETERS.md, not probed here.
add_executable(cycle76_harness
    tools/cycle76_harness.cpp)
target_include_directories(cycle76_harness PRIVATE include)
target_link_libraries(cycle76_harness PRIVATE linkpoint_base_stub_obj)

# payment_harness — mirror cycle 77 (Dec 2, 2026): confirmed L$
# payment modal, PayPriceReply support, and tappable balance
# notices (Android remote main a5a82c21, Merge PR #3). The pure
# payment helpers (preset resolution, custom visibility,
# suggestion, digit sanitize, positive-amount parse, draft
# amount, validate in trunk order, description sanitize,
# confirm gates, validation messages) are computed for real
# by the stub, transcribed from the trunk blobs; the session
# verbs fail honestly as LP_NOT_LINKED until the base exports
# the ABI — except lp_payment_submit, which refuses an
# unconfirmed draft with LP_ILLEGAL_STATE even against the
# stub, so the confirm gate itself is testable without a
# session. Same standing as the other harnesses: a LINK CHECK
# ONLY. The Qt 6 consumption (payment dialog + balance &
# payments dialog, keyboard-first, XDG config) and the live
# legs are specified in docs/PAYMENT-PARAMETERS.md, not
# probed here. NO real L$ transfer leg — sending real money
# is Joe-gated.
add_executable(payment_harness
    tools/payment_harness.cpp)
target_include_directories(payment_harness PRIVATE include)
target_link_libraries(payment_harness PRIVATE linkpoint_base_stub_obj)

# world_hud_harness — mirror cycle 78 (Dec 2, 2026): World HUD
# accessibility + input focus (Android remote main 8c719052f,
# Merge PR #17). The pure helpers (action table, chord
# label/serialize/parse, config defaults/serialize/parse,
# conflicts, resolve, shapeAxis, axes motion, node labels,
# bounds expansion, node sort, step constants) are computed
# for real by the stub, transcribed from the trunk blobs at
# that merge; the session verbs (focus gates, dispatch,
# config get/set, rebind capture, HUD virtual nodes /
# activate / tap) fail honestly as LP_NOT_LINKED until the
# base exports the ABI. Same standing as the other
# harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (D-pad, zoom/HUD-scale/fly controls, rebind dialog,
# live-region banner, AT-SPI notes, XDG config) and the
# live legs are specified in
# docs/WORLD-HUD-A11Y-PARAMETERS.md, not probed here.
add_executable(world_hud_harness
    tools/world_hud_harness.cpp)
target_include_directories(world_hud_harness PRIVATE include)
target_link_libraries(world_hud_harness PRIVATE linkpoint_base_stub_obj)

# pr7_a11y_harness — mirror cycle 81 (Dec 2, 2026): PR #7 map tile
# grid / radar spatial summary / logo & crystal accessibility +
# the 1440e2c4 onColorFor + status-token pure helpers (Android
# remote main ccfab4bf / commit 1440e2c4). The pure helpers
# (grid description/tiles, radar bearing/summary, logo gates,
# lockup sizes/colours, loader keyframes, on-colour resolution,
# status-token chain) are computed for real by the stub,
# transcribed from the trunk diffs + MapRadarLogoAccessibilityTest;
# there is no session verb in this section. Same standing as the
# other harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (QAccessible grid role, AT-SPI, XDG reduced-motion setting,
# keyboard-first, XDG config) and the live legs are specified in
# docs/PR7-A11Y-PARAMETERS.md, not probed here.
add_executable(pr7_a11y_harness
    tools/pr7_a11y_harness.cpp)
target_include_directories(pr7_a11y_harness PRIVATE include)
target_link_libraries(pr7_a11y_harness PRIVATE linkpoint_base_stub_obj)

# pr5_group_harness — mirror cycle 82 (Dec 2, 2026): PR #5 group
# chat sessions / group notices / interactive pending offer cards
# (Android remote main merge 0637ec86). The pure helpers (bucket
# parse/encode, asset-type labels, notice payload split,
# invitation group-name extraction, .ics event build) are computed
# for real by the stub, transcribed from the trunk diff +
# GroupAndOffersTest.kt goldens; the session verbs fail honestly
# as LP_NOT_LINKED until the base exports the ABI. Same standing
# as the other harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (Groups/Chat dock, offer cards, notice detail sheet, .ics share
# sheet, keyboard-first, XDG config) and the live legs are specified
# in docs/PR5-GROUP-CHAT-PARAMETERS.md, not probed here.
add_executable(pr5_group_harness
    tools/pr5_group_harness.cpp)
target_include_directories(pr5_group_harness PRIVATE include)
target_link_libraries(pr5_group_harness PRIVATE linkpoint_base_stub_obj)

# pr15_inventory_harness — mirror cycle 83 (Dec 2, 2026): PR #15
# AISv3 inventory mutations + item actions in InventoryScreen
# (Android remote main merge e2a91ee2). The pure helpers
# (HTTP method dispatch, AIS URL building + id extraction,
# inventory-state helpers, action capabilities, name
# cleaning, notecard parse/encode) are computed for real by
# the stub, transcribed from the trunk diff + AisClientTest /
# InventoryMutationsSessionTest / InventoryRepositoryTest /
# NotecardParserTest / InventoryActionLogicTest goldens; the
# session verbs fail honestly as LP_NOT_LINKED until the base
# exports the ABI. Same standing as the other harnesses: a
# LINK CHECK ONLY. The Qt 6 consumption (InventoryScreen
# workspace, search, breadcrumb, action sheet, rename/move
# dialogs, landmark confirm, notecard reader modal,
# keyboard-first, XDG config) and the live legs are specified
# in docs/PR15-INVENTORY-PARAMETERS.md, not probed here.
add_executable(pr15_inventory_harness
    tools/pr15_inventory_harness.cpp)
target_include_directories(pr15_inventory_harness PRIVATE include)
target_link_libraries(pr15_inventory_harness PRIVATE linkpoint_base_stub_obj)

# diagnostics_popup_harness — mirror cycle 84 (Dec 2, 2026): PR #20
# post-crash GitHub "Send bug report" popup on LoginScreen
# (Android remote main merge 474f28cf). The pure helpers (RFC 3986
# query encoding, issue-title slicing, issue-URL composition, the
# login popup decision, the login "Send bug report" button label)
# are computed for real by the stub, transcribed from the trunk
# diff + CrashCaptureAndLoginPopupTest.kt / the GitHub builder
# golden in BugReportAndMatParserTest.kt; the session verbs
# (tiered builder, send-to-GitHub, manual send, dismiss/reopen,
# pending prompt, unacknowledged-crash id) fail honestly as
# LP_NOT_LINKED until the base exports the ABI. Same standing as
# the other harnesses: a LINK CHECK ONLY. The Qt 6 consumption
# (login-dialog popup, diagnostics overlay, xdg-open launch,
# QClipboard copy, XDG config sync write) and the live legs are
# specified in docs/DIAGNOSTICS-POPUP-PARAMETERS.md, not probed
# here.
add_executable(diagnostics_popup_harness
    tools/diagnostics_popup_harness.cpp)
target_include_directories(diagnostics_popup_harness PRIVATE include)
target_link_libraries(diagnostics_popup_harness PRIVATE linkpoint_base_stub_obj)

# water_prim_harness — mirror cycle 85 (Dec 2, 2026): Killer Frost
# water prims, render-decision half (Android remote main 0fb524a8;
# marker + description-parser half v2.0.0.53 d24b2cb3). The pure
# helpers (marker test, surface-face test, clarity/fog-density
# formulas, untortured-box and yaw-only tests, the description
# parser, the face-0 reads, the DEFAULT_WATER filler, and the
# description-over-EEP resolution) are computed for real by the
# stub, transcribed from WaterPrimRender.kt / WaterPrim.kt /
# WaterPrimRenderTest.kt; plan_for and the tracker verbs fail
# honestly as LP_NOT_LINKED until the base exports the ABI.
# Same standing as the other harnesses: a LINK CHECK ONLY. The
# Qt 6 consumption (hide the marked prim's faces, draw water on
# the surface faces at waterLevel, finite-box side walls) and the
# live legs are specified in docs/WATER-PRIMS-PARAMETERS.md, not
# probed here.
add_executable(water_prim_harness
    tools/water_prim_harness.cpp)
target_include_directories(water_prim_harness PRIVATE include)
target_link_libraries(water_prim_harness PRIVATE linkpoint_base_stub_obj)

# water_draw_harness — mirror cycle 87 (Dec 2, 2026): Killer Frost
# water prims, draw half (Android remote main 7e523fd1; decision
# half was cycle 85, 0fb524a8). The pure helpers (sculpt gate,
# footprint-vertex projection, footprint bounds, index guard,
# prim-local wave-direction rotation, analytic wave tables) are
# computed for real by the stub, transcribed from
# WaterPrimRender.surfaceFootprint / WaterPrimRenderer.sync /
# footprintBounds / updateUniforms / Math.kt Quat.rotate at
# 7e523fd1; surface_footprint and the draw-set verbs fail
# honestly as LP_NOT_LINKED until the base exports the ABI.
# Same standing as the other harnesses: a LINK CHECK ONLY. The
# Filament consumption (one water entity per marked prim, hide
# the prim's faces, draw water on the surface faces at
# waterLevel) and the live legs are specified in
# docs/WATER-PRIMS-DRAW-PARAMETERS.md, not probed here.
add_executable(water_draw_harness
    tools/water_draw_harness.cpp)
target_include_directories(water_draw_harness PRIVATE include)
target_link_libraries(water_draw_harness PRIVATE linkpoint_base_stub_obj)

# water_wall_harness — mirror cycle 88 (Dec 2, 2026): Killer Frost
# water prims, finite-box side walls (Android remote main
# b8e4fb27; draw half was cycle 87, 7e523fd1). The pure
# helpers (wall geometry from local bounds, fogKS) are
# computed for real by the stub, transcribed from
# WaterPrimRender.wallGeometry / Materials.applyPrimWaterFog
# / WaterPrimRenderTest.kt (22 tests) at b8e4fb27; the
# mesh-bounds lookup and the draw sync (which owns the
# Filament prim_blend wall entity) fail honestly as
# LP_NOT_LINKED until the base exports the ABI. Same
# standing as the other harnesses: a LINK CHECK ONLY. The
# Filament consumption (one prim_blend wall entity per
# finite-box prim, face-0 colour + wallAlpha, live lighting,
# fog by the prim's own water) and the live leg L-WPD-7 are
# specified in docs/WATER-WALL-PARAMETERS.md, not probed here.
add_executable(water_wall_harness
    tools/water_wall_harness.cpp)
target_include_directories(water_wall_harness PRIVATE include)
target_link_libraries(water_wall_harness PRIVATE linkpoint_base_stub_obj)

# displacer_harness — mirror cycle 89 (Dec 2, 2026): Killer Frost
# water prims, displacer cuts of region + prim water (Android
# remote main dedb0723; side walls were cycle 88, b8e4fb27).
# The pure helpers (cut from local bounds, per-level
# selection, slot packing, wake slope) are computed for
# real by the stub, transcribed from WaterPrimRender.
# displacerCut / cutsForLevel / worldBounds, Materials.
# applyDisplacers, water.mat displacerCut, and the 7 new
# WaterPrimRenderTest vectors + 5 WaterDisplacerMaterialTest
# vectors at dedb0723; the mesh-bounds lookup (cut_resolve)
# fails honestly as LP_NOT_LINKED until the base exports
# the ABI. Same standing as the other harnesses: a LINK
# CHECK ONLY. The Filament consumption (discard cut
# fragments before the normal fetch, perturb both normals
# within the 1 m wake band, displacer prim's faces stay
# drawn + pickable) and the live legs L-WPD-8–L-WPD-11 are
# specified in docs/WATER-PRIMS-DISPLACER-PARAMETERS.md,
# not probed here.
add_executable(displacer_harness
    tools/displacer_harness.cpp)
target_include_directories(displacer_harness PRIVATE include)
target_link_libraries(displacer_harness PRIVATE linkpoint_base_stub_obj)

# pr18_payment_group_harness — mirror cycle 86 (Dec 2, 2026): PR #18
# payment post-merge regressions (Android remote main 15ea10ce;
# WorldActionSheet zero-UUID pay-target fallback, group-owned
# object owner resolution in the payment-confirmation path,
# requestGroupNames on the ObjectProperties / ObjectUpdate
# paths, Medium 5 -> Medium 10 doc correction). The pure
# helpers (pay-target owner fallback, group-owner label,
# owner/group decision) are computed for real by the stub,
# transcribed from WorldActionSheet.kt :419 and ViewerSession.kt
# :1368-1431 / :1501-1506 / :1876-1884 / :2852-2860 at 15ea10ce;
# the two session verbs fail honestly as LP_NOT_LINKED until
# the base exports the ABI. Same standing as the other
# harnesses: a LINK CHECK ONLY. The Qt 6 consumption (pay
# dialog owner line, group-owned label) and the live legs are
# specified in docs/PR18-PAYMENT-GROUP-PARAMETERS.md, not
# probed here.
add_executable(pr18_payment_group_harness
    tools/pr18_payment_group_harness.cpp)
target_include_directories(pr18_payment_group_harness PRIVATE include)
target_link_libraries(pr18_payment_group_harness PRIVATE linkpoint_base_stub_obj)

# pr12_a11y_harness — mirror cycle 90 (Dec 3, 2026): PR #12
# accessible form controls + live-region semantics (Android
# remote main 6f17fea9; AccessibleControls.kt + 17 migrated
# screens). The pure helpers (slider formatting with the
# Kotlin roundToInt rule, milestone state, progress fraction,
# milestone colours composed from the PR #7 theme verbs, chat
# authorship/header/body/row/coalesced text) are computed for
# real by the stub, transcribed from AccessibleControls.kt /
# AccessibleControlsTest.kt at 6f17fea9; the session verbs
# (announce, text-input focus, coalescer) fail honestly as
# LP_NOT_LINKED until the base exports the ABI. Same standing
# as the other harnesses: a LINK CHECK ONLY. The Qt 6
# consumption (single focus stops, AT-SPI live regions, 44 px
# floor, login-first parameters) and the live legs are
# specified in docs/PR12-A11Y-FORM-CONTROLS-PARAMETERS.md,
# not probed here.
add_executable(pr12_a11y_harness
    tools/pr12_a11y_harness.cpp)
target_include_directories(pr12_a11y_harness PRIVATE include)
target_link_libraries(pr12_a11y_harness PRIVATE linkpoint_base_stub_obj)

# water_envmap_harness — mirror cycle 91 (Dec 3, 2026): Killer
# Frost water prims, reflections cubemap bind for prim water
# (Android remote main 0985e441; the pure :core resolver
# resolveEnvironmentMapBind + WaterPrimRenderer.
# bindEnvironmentMap, called from WorldRenderer.syncEnvironment
# beside the region bind). The pure resolver is computed for
# real by the stub, transcribed from EnvironmentMapBind.kt /
# EnvironmentMapBindTest.kt at 0985e441 (all 7 vectors,
# stand-in texture handles — identity is pointer equality,
# the C ABI form of the trunk's generic `===`); the bind
# session verb fails honestly as LP_NOT_LINKED until the base
# exports the ABI. Same standing as the other harnesses: a
# LINK CHECK ONLY. The Filament consumption (same cubemap on
# region + prim water, both syncEnvironment branches, fresh
# prim starts bound) and the live legs L-WPD-12–L-WPD-15 are
# specified in docs/WATER-PRIMS-ENVMAP-PARAMETERS.md, not
# probed here. The underwater variant is explicitly NOT in
# this commit and is not mirrored here.
add_executable(water_envmap_harness
    tools/water_envmap_harness.cpp)
target_include_directories(water_envmap_harness PRIVATE include)
target_link_libraries(water_envmap_harness PRIVATE linkpoint_base_stub_obj)

# water_underwater_harness — mirror cycle 92 (Dec 3, 2026): Killer
# Frost water prims, underwater variant when the eye drops below a
# prim's level (Android remote main 84017d51; the pure :core
# isEyeInsideVolume ray-parity test + WaterPrimRenderer's per-prim
# underwater swap + U0 gate, computed at plan time in
# WorldRenderer). The pure eye test is computed for real by the
# stub, transcribed from WaterPrimRender.kt at 84017d51 (all 6 new
# trunk vectors, plus the level-gate equality case and the
# hollow-wall-material case); the U0 gate and the wall / uwMi fog
# density are checked through lp_water_fog_modified_density; the
# eye-over-mesh and swap session verbs fail honestly as
# LP_NOT_LINKED until the base exports the ABI. Same standing as
# the other harnesses: a LINK CHECK ONLY. The Filament consumption
# (one underwater.mat instance per prim, swap on state change,
# walls taking the modified density while underwater) and the live
# legs L-WPD-16–L-WPD-20 are specified in
# docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md, not probed here.
add_executable(water_underwater_harness
    tools/water_underwater_harness.cpp)
target_include_directories(water_underwater_harness PRIVATE include)
target_link_libraries(water_underwater_harness PRIVATE linkpoint_base_stub_obj)

# cubemap_source_harness — mirror cycle 93 (Dec 3, 2026):
# reflections cubemap source, the live texture feed for the
# cycle-91 bind seam (Android remote main 84017d51; the pure
# :core DynamicCubemap generator + the ReflectionsManager
# lifecycle, consumed through WorldRenderer.syncEnvironment).
# The ten pure helpers are computed for real by the stub,
# transcribed from DynamicCubemap.kt at 84017d51 (face mapping,
# R11F_G11F_B10F packing, mip-chain box average, size
# accounting — the DynamicCubemapTest vectors that do not need
# the sky function); the seven session verbs + the region-water
# bind fail honestly as LP_NOT_LINKED until the base exports
# the ABI. Same standing as the other harnesses: a LINK CHECK
# ONLY. The Filament consumption (one cubemap Texture + Skybox,
# per-face upload, retired-texture deferral) and the live legs
# L-WPD-21–L-WPD-25 are specified in
# docs/REFLECTIONS-CUBEMAP-SOURCE-PARAMETERS.md, not probed here.
add_executable(cubemap_source_harness
    tools/cubemap_source_harness.cpp)
target_include_directories(cubemap_source_harness PRIVATE include)
target_link_libraries(cubemap_source_harness PRIVATE linkpoint_base_stub_obj)

# swo_keys_harness — mirror cycle 94 (Dec 3, 2026):
# S/W/O renderer keys on prim water (Android remote main
# 1e424b26; the :core WaterPrimWind resolver + the per-sync
# application in WaterPrimRenderer.updateUniforms). The
# four pure helpers are computed for real by the stub
# (WaterPrimWindTest vectors verbatim); the per-sync
# application is pinned through a harness-local model of
# the sync lines — the sync itself stays LP_NOT_LINKED
# until the base exports the ABI. Same standing as the
# other harnesses: a LINK CHECK ONLY. No .mat change.
add_executable(swo_keys_harness
    tools/swo_keys_harness.cpp)
target_include_directories(swo_keys_harness PRIVATE include)
target_link_libraries(swo_keys_harness PRIVATE linkpoint_base_stub_obj)

# uwavedir_consumer_harness — mirror cycle 95 (Dec 3, 2026):
# C94-1 lit-program uWaveDir uniforms + normal-map scroll —
# the W/O consumer (Android remote main 1e424b26, the same
# trunk commit cycle 94 mirrored; water.mat UNCHANGED
# there). The three pure helpers (scroll / combine / feed
# builder) are computed for real by the stub against the
# trunk's water.mat recipe + updateUniforms lines; the
# per-sync application + applied-id bind gate are pinned
# through harness-local models — the sync itself stays
# LP_NOT_LINKED until the base exports the ABI. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# No .mat change, no Qt 6 build.
add_executable(uwavedir_consumer_harness
    tools/uwavedir_consumer_harness.cpp)
target_include_directories(uwavedir_consumer_harness PRIVATE include)
target_link_libraries(uwavedir_consumer_harness PRIVATE linkpoint_base_stub_obj)

# turbulence_harness — mirror cycle 96 (Dec 3, 2026):
# T turbulence on prim water (Android remote main
# 20ed5243, "feat(app): Killer Frost water prims — T
# turbulence on prim water"). The four pure helpers
# (clamp / resolve / T-aware combine / analytic slope)
# are computed for real by the stub against the trunk's
# water.mat :197 wavef line + :246 slope line and the
# WaterTurbulenceMaterialTest 4/4 vectors; the per-sync
# application (uTurbulence per kept prim per sync inside
# lp_water_prim_draw_sync) is pinned through a
# harness-local model — the sync itself stays
# LP_NOT_LINKED until the base exports the ABI. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# water.mat DID change on the trunk this cycle (the
# uTurbulence declaration + wavef/slope lines); no Qt 6
# build. CI NOTE (session 314): CI #42 + Publish #65
# FAILED on 20ed5243 — recorded, not diagnosed here.
add_executable(turbulence_harness
    tools/turbulence_harness.cpp)
target_include_directories(turbulence_harness PRIVATE include)
target_link_libraries(turbulence_harness PRIVATE linkpoint_base_stub_obj)

# analytic_fallback_harness — mirror cycle 97 (Dec 3, 2026):
# analytic four-wave fallback on prim water (Android remote
# main 20ed5243, the SAME trunk commit cycle 96 pinned for
# T — "feat(app): Killer Frost water prims — T turbulence
# on prim water"). The three pure helpers (slope loop +
# footprint fade + (1 + T) / fresnel / normal) are computed
# for real by the stub against the trunk's water.mat
# :220-254 analytic branch and the WaterPrimRenderer.kt
# :313-318 wave tables; the per-sync application (wave
# tables once at create, uTime / uPixelAngle /
# uFresnelScale / uFresnelOffset / uTurbulence per kept
# prim per sync inside lp_water_prim_draw_sync) is pinned
# through a harness-local model — the sync itself stays
# LP_NOT_LINKED until the base exports the ABI. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# water.mat did NOT change on the trunk this cycle (the
# analytic branch is already in 20ed5243); no Qt 6 build.
add_executable(analytic_fallback_harness
    tools/analytic_fallback_harness.cpp)
target_include_directories(analytic_fallback_harness PRIVATE include)
target_link_libraries(analytic_fallback_harness PRIVATE linkpoint_base_stub_obj)

# mesh_sculpt_supply_harness — mirror cycle 104 (Dec 3, 2026):
# Killer Frost water prims, mesh/sculpt prim supply
# (LlMesh→PrimMesh; Android remote main 3b0b7c70 —
# "feat(app): Killer Frost water prims — mesh/sculpt prim
# supply (LlMesh→PrimMesh)"). The pure triangulate verbs
# (PrimMesh.triangulated(): one face per triangle, fresh
# sequential triangle ids, out-of-range triples dropped,
# degenerate kept, skin dropped) are computed for real by
# the stub against the trunk's PrimVolume.kt /
# WaterPrimRender.kt / WorldRenderer.kt at 3b0b7c70; the
# supply-kind / supply-decision / finite-box-for-supply
# helpers pin the syncWaterPrims branch + the parametric-only
# finite-box gate; the session verb (lp_water_prim_supply_mesh,
# the cpuFacesForPick end) fails honestly as LP_NOT_LINKED
# until the base exports the ABI. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(mesh_sculpt_supply_harness
    tools/mesh_sculpt_supply_harness.cpp)
target_include_directories(mesh_sculpt_supply_harness PRIVATE include)
target_link_libraries(mesh_sculpt_supply_harness PRIVATE linkpoint_base_stub_obj)

# dynamic_waves_harness — mirror cycle 105 (Dec 3, 2026):
# Killer Frost water prims, Y dynamic waves (Android remote
# main e32ae6d3 — "feat(app): Killer Frost water prims — Y
# dynamic waves freeze the wave field"). The four pure helpers
# (resolve / wave time / analytic phase / region-water
# constant) are computed for real by the stub against the
# trunk's water.mat :109 declaration, :189 scroll-time gate
# and :261 phase gate and the WaterDynamicWavesMaterialTest
# 5/5 vectors; the per-sync application (uDynamicWaves per
# kept prim per sync inside lp_water_prim_draw_sync) and the
# wake-phase / scroll-offset models are pinned through
# harness-local models — the sync itself stays LP_NOT_LINKED
# until the base exports the ABI. Same standing as the other
# harnesses: a LINK CHECK ONLY. water.mat DID change on the
# trunk this cycle (the uDynamicWaves declaration + both gate
# lines); no Qt 6 build.
add_executable(dynamic_waves_harness
    tools/dynamic_waves_harness.cpp)
target_include_directories(dynamic_waves_harness PRIVATE include)
target_link_libraries(dynamic_waves_harness PRIVATE linkpoint_base_stub_obj)

# caustics_harness — mirror cycle 109 (Dec 3, 2026):
# Killer Frost water prims, C caustics shimmer on the
# refracted colour (Android remote main 73c9bdb6 —
# "feat(app): Killer Frost water prims — C caustics shimmer
# on the refracted colour"). The four pure helpers
# (clamp / resolve / term / modulate) are computed for
# real by the stub against the trunk's water.mat :114
# declaration and :327-328 fragment lines and the
# WaterCausticsMaterialTest 5/5 vectors; the per-sync
# application (uCaustics per kept prim per sync inside
# lp_water_prim_draw_sync) and the refracted-only rule
# are pinned through harness-local models — the sync
# itself stays LP_NOT_LINKED until the base exports the
# ABI. Same standing as the other harnesses: a LINK CHECK
# ONLY. water.mat DID change on the trunk this cycle (the
# uCaustics declaration + the two fragment lines); no Qt 6
# build.
add_executable(caustics_harness
    tools/caustics_harness.cpp)
target_include_directories(caustics_harness PRIVATE include)
target_link_libraries(caustics_harness PRIVATE linkpoint_base_stub_obj)

# tpv_harness — mirror cycle 110 (Dec 3, 2026):
# TPV 3-gap fix (Android remote main 41e8d244 + follow-up
# 7d63ca88): real build version at login, in-app ToS acceptance
# gate, not-Linden-Lab disclosure. The two pure functions
# (lp_grid_terms_url, lp_login_effective_version) are computed
# for real by the stub against the trunk's Login.kt +
# LoginTest.kt vectors; lp_login_describe_failure's
# critical-message surfacing + the 7d63ca88 null-check shape are
# checked through the stub's real implementation; lp_login with
# the new request fields fails honestly as base_not_linked.
# The ToS persistence itself has no lp_ symbol by design
# (shell-side QSettings) — see docs/TPV-COMPLIANCE-PARAMETERS.md.
# Same standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(tpv_harness
    tools/tpv_harness.cpp)
target_include_directories(tpv_harness PRIVATE include)
target_link_libraries(tpv_harness PRIVATE linkpoint_base_stub_obj)

# v_volumetric_harness — mirror cycle 111 (Dec 3, 2026):
# Killer Frost water prims, V volumetric lighting —
# sun-direction brightening of the underwater fog
# (Android remote main 09a2beda — "feat(water): V
# volumetric lighting — sun-direction brightening of
# the underwater fog"). The three pure helpers
# (resolve / term / modulate) are computed for real by
# the stub against the trunk's underwater.mat :47-48
# declarations, :106-107 gate + term and :109 fog
# modulation and the WaterVolumetricMaterialTest 5/5
# vectors; the per-sync application (uVolumetric +
# uLightDir per kept prim per sync on the prim's
# underwater instance inside lp_water_prim_draw_sync)
# and the fog-only rule are pinned through
# harness-local models — the sync itself stays
# LP_NOT_LINKED until the base exports the ABI. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# underwater.mat DID change on the trunk this cycle
# (the uLightDir + uVolumetric declarations and the
# gate/term/modulation lines); no Qt 6 build.
add_executable(v_volumetric_harness
    tools/v_volumetric_harness.cpp)
target_include_directories(v_volumetric_harness PRIVATE include)
target_link_libraries(v_volumetric_harness PRIVATE linkpoint_base_stub_obj)

# r_d_p_refraction_harness — mirror cycle 112 (Dec 3, 2026):
# Killer Frost water prims, R/D/P refraction resolution —
# the pure :core resolver as a C ABI contract for the
# future screen-sample pass (Android remote main d7fb4747
# — "feat(water): R/D/P refraction resolution — :core
# contract for the screen-sample pass"). The one pure
# helper (lp_water_prim_refraction_resolve) is computed
# for real by the stub against the trunk's
# WaterPrimRefraction.kt resolve and the
# WaterPrimRefractionTest 10/10 vectors, plus the parse
# layer (WaterPrim.kt :93-102) feeding the resolver end
# to end; the per-sync application is the render-target
# pass, which does not exist yet — water.mat and
# underwater.mat have no R/D/P/a/b consumer today, and
# this harness does not pretend otherwise. Same standing
# as the other harnesses: a LINK CHECK ONLY. No .mat
# change, no filamat recompile; no Qt 6 build.
add_executable(r_d_p_refraction_harness
    tools/r_d_p_refraction_harness.cpp)
target_include_directories(r_d_p_refraction_harness PRIVATE include)
target_link_libraries(r_d_p_refraction_harness PRIVATE linkpoint_base_stub_obj)

# preset_groups_harness — mirror cycle 115 (Dec 3, 2026):
# Collapsible preset groups in the appearance picker —
# the per-group expand/collapse model (Android remote main
# c3c5a6e0 — "feat(ui): add collapsible preset groups to
# appearance picker"). The pure helpers (group order /
# counts / taglines / labels / visible set / mask math /
# count text / header model / active summary) are computed
# for real by the stub against the trunk's
# AppearancePicker.kt + SettingsThemeStyle.kt +
# SettingsThemeStyleTest.kt rules; the session verbs
# (live expanded mask + family filter) fail honestly.
# Same standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build; the expanded mask is session-only
# (rememberSaveable), never persisted to theme.json.
add_executable(preset_groups_harness
    tools/preset_groups_harness.cpp)
target_include_directories(preset_groups_harness PRIVATE include)
target_link_libraries(preset_groups_harness PRIVATE linkpoint_base_stub_obj)

# render_settings_harness — mirror cycle 116 (Dec 3, 2026):
# Render settings from Android remote main 6bb511b5 (render-settings
# half ONLY — draw distance / max objects / LOD factor prefs, the
# 7-step SL Quality & Speed presets, saved-preset JSON codec,
# dynamic resolution + battery saver, adaptive V-Sync + power state,
# predictive texture preloading tuning). The pure helpers are
# computed for real by the stub against the trunk rules; the session
# verbs (live settings, saved presets, live VSync decision, live
# power telemetry) fail honestly. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build; the WRO
# Choreographer 30 FPS gate is test-only dead code on the trunk and
# is deliberately NOT declared — the live gate is
# lp_vsync_should_render_frame.
add_executable(render_settings_harness
    tools/render_settings_harness.cpp)
target_include_directories(render_settings_harness PRIVATE include)
target_link_libraries(render_settings_harness PRIVATE linkpoint_base_stub_obj)

# water_target_harness — mirror cycle 117 (Dec 3, 2026):
# Water render-target pass scaffold from Android remote main
# 9ec76b87 ("feat(water): render-target pass scaffold — water
# layer + second View + offscreen target"). The pure helpers
# (layer-mask math, target size + describe, entity predicate)
# are computed for real by the stub against the trunk's
# WaterRenderLayers.kt + RefractionPass.kt rules and the
# WaterRenderLayersTest 10/10 vectors; the pass lifecycle
# (create / destroy / resize / render / is_ready) fails
# honestly (no Filament engine in the stub). The texture is
# unconsumed on the trunk — no readback / sampler symbol is
# declared or checked. Same standing as the other harnesses:
# a LINK CHECK ONLY. No Qt 6 build.
# UPDATE cycle 118: the texture IS now consumed — water.mat
# samples it (11b5e5d2); the consumption contract + harness
# live in the water_refraction_harness target below.
add_executable(water_target_harness
    tools/water_target_harness.cpp)
target_include_directories(water_target_harness PRIVATE include)
target_link_libraries(water_target_harness PRIVATE linkpoint_base_stub_obj)

# water_refraction_harness — mirror cycle 118 (Dec 3, 2026):
# Screen-space refraction consumption from Android remote
# main 11b5e5d2 ("feat(water): screen-space refraction —
# water.mat samples the RefractionPass texture (R/D/P)").
# The pure helpers (bind resolve, fog factor, sample-active
# gate) are computed for real by the stub against the
# trunk's water.mat fragment formulas + the
# WaterRefractionMaterialTest 11/11 vectors; the region
# plan is the existing lp_water_prim_refraction_resolve
# called with the EEP scales + SIMPLE defaults; the two
# bind verbs (region + prim water) fail honestly (no
# Filament engine in the stub). The three known-unverified
# points from the .mat comment (double tone-mapping, the
# transparent-blend ghost, stereo sampling the last
# mono-pass texture) are open items, not checks. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(water_refraction_harness
    tools/water_refraction_harness.cpp)
target_include_directories(water_refraction_harness PRIVATE include)
target_link_libraries(water_refraction_harness PRIVATE linkpoint_base_stub_obj)

# per_eye_refraction_harness — mirror cycle 119 (Dec 3, 2026):
# Per-eye refraction pass for the stereoscopic preview from
# Android remote main e5839404 ("feat(water): per-eye
# refraction pass for the stereoscopic preview"). The pure
# helpers (eye-viewport split with the odd pixel to the
# right eye, eye target shape, stereo aspect, null-eye
# predicate) are computed for real by the stub against
# the trunk's WorldRenderer.surfaceChanged / doFrame
# stereo-branch rules; the pass-texture accessor returns
# NULL and the single call-site bind verb fails honestly
# (no Filament engine in the stub). The cycle-118 point
# "stereo samples the last mono-pass texture" is CLOSED
# by this chunk; the other two known-unverified points
# (double tone-mapping, transparent-blend ghost) stay
# open items, not checks. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(per_eye_refraction_harness
    tools/per_eye_refraction_harness.cpp)
target_include_directories(per_eye_refraction_harness PRIVATE include)
target_link_libraries(per_eye_refraction_harness PRIVATE linkpoint_base_stub_obj)

# asset_upload_harness — mirror cycle 120 (Dec 3, 2026):
# Asset upload workflow (Local Asset Upload Studio) from
# Android remote main 6bb511b5 ("feat: add asset upload
# workflow and render settings", asset-upload half only).
# The pure helpers (kind detection, permission mask,
# readiness gate, inspectors, Collada axis/shininess/GLB/
# fan, mesh encoder routing, cache buckets/policy/purge,
# preloader planner scores, avatar-system support) are
# computed for real by the stub against the trunk's
# AssetUploadLogic / ColladaToGltfConverter /
# MeshUploadEncoder / DiskByteCache / BackgroundAssetCache /
# PredictiveTexturePreloader / AvatarAppearance / AvatarRig
# rules; the twenty session verbs fail honestly as
# LP_NOT_LINKED (a real upload needs a live session AND the
# region's NewFileAgentInventory capability). Also carries
# the cycle-120 correction to lp_predictive_outer_range_meters
# (trunk takes min(draw*1.18, draw+36), not the sum cycle 116
# computed). Same standing as the other harnesses: a LINK
# CHECK ONLY. No Qt 6 build.
add_executable(asset_upload_harness
    tools/asset_upload_harness.cpp)
target_include_directories(asset_upload_harness PRIVATE include)
target_link_libraries(asset_upload_harness PRIVATE linkpoint_base_stub_obj)

# o1_layout_harness — mirror cycle 122 (Dec 3, 2026):
# O1 layout-model core (dock / panel-registry / per-pack
# geometry) from linkpoint-pc remote main 6347fa00
# (PcLayoutModel.kt +933, SelfTest V-O1-1..V-O1-13). The pure
# model (registry, six pack geometries, panel ops, rects,
# unobstructed fraction, persistence) is computed for real
# by the stub; the harness vectors are the conformance suite
# the real .so must reproduce number-for-number. Same standing
# as the other harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(o1_layout_harness
    tools/o1_layout_harness.cpp)
target_include_directories(o1_layout_harness PRIVATE include)
target_link_libraries(o1_layout_harness PRIVATE linkpoint_base_stub_obj)

# gamepad_harness — mirror cycle 123 (Dec 3, 2026):
# gamepad controller mapping visualizer from
# Linkpoint-Android remote main 738b1860
# (WorldInput.kt +320/-40, ControllerMappingDiagram.kt NEW
# +1063, ControlsSettingsScreen.kt +246/-149, MoreScreens.kt
# +32/-4, GamepadVisualMappingTest.kt NEW +120). The pure
# model (presets, catalog, labels, rebind/unbind, v=2
# serialization, stick-mode axes) is computed for real by
# the stub; the harness vectors T1-T8 are the conformance
# suite the real .so must reproduce number-for-number.
# Same standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(gamepad_harness
    tools/gamepad_harness.cpp)
target_include_directories(gamepad_harness PRIVATE include)
target_link_libraries(gamepad_harness PRIVATE linkpoint_base_stub_obj)

# o2_docked_harness — mirror cycle 125 (Dec 4, 2026):
# O2 docked session window (the Swing adapter over the O1
# layout model) from linkpoint-pc remote main ee11e998
# (local eb41fed; PcDockedWindow.kt NEW +604,
# PcLayoutModel.kt +7 floatRect gated on open, Main.kt
# +159/- wiring + raisePanel fix, AppConfig.kt +10
# layout.docked.enabled flag, SelfTest V-O2-1..V-O2-12).
# The pure adapter decisions (the 25 tab slots, the flag
# parse, the V-O2-4 home chains, dialog visibility + rect,
# raise, chat modes, minimap corner, guarded-builder texts)
# are computed for real by the stub; the harness vectors are
# the conformance suite the real .so must reproduce
# number-for-number. Same standing as the other harnesses:
# a LINK CHECK ONLY. No Qt 6 build.
add_executable(o2_docked_harness
    tools/o2_docked_harness.cpp)
target_include_directories(o2_docked_harness PRIVATE include)
target_link_libraries(o2_docked_harness PRIVATE linkpoint_base_stub_obj)

# o5_layout_harness — mirror cycle 131 (Dec 4, 2026):
# O5 layout-pack switcher (the in-app pack switch, live, no
# relogin) from linkpoint-pc remote main 67d11c48
# (local 7b0b330, tree 88ed49d5, parent f02e37ba;
# PcDockedWindow.kt switchPack + loadLayoutState +
# saveLayoutState, PcLayoutModel.kt fromPropertiesForPack,
# Main.kt Settings combo + header quick-switcher, SelfTest
# V-O5-1..V-O5-13). The pure switcher decisions (the switch
# sequence, the forced per-pack loader, the merge-save, the
# nav-chrome placement data, the pack display strings, the
# status line) are computed for real by the stub; the harness
# vectors are the conformance suite the real .so must
# reproduce number-for-number. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(o5_layout_harness
    tools/o5_layout_harness.cpp)
target_include_directories(o5_layout_harness PRIVATE include)
target_link_libraries(o5_layout_harness PRIVATE linkpoint_base_stub_obj)

# tone_mapping_harness — mirror cycle 132 (Dec 4, 2026):
# Refraction-pass tone-mapping / post-processing fix from
# Linkpoint-Android remote main 6d1e7a7f (parent e5839404;
# RefractionPass.kt +15, WaterRefractionMaterialTest.kt
# +19/-4 with the new refractionPassDisablesPostProcessing
# test, materials/water.mat +7/-5 comment only). The pure
# helpers (the refraction post accessor, the effective
# sample operator LINEAR, the view post resolver — main
# from the E-5 glow gate, every refraction kind post OFF
# regardless of glow, HUD post OFF) are computed for real
# by the stub; the harness vectors are the conformance
# suite the real .so must reproduce number-for-number.
# The session verb (pass post_enabled) fails honestly as
# LP_NOT_LINKED (no Filament engine in the stub). This
# chunk CLOSES the cycle-118 known-unverified point (1),
# possible double tone-mapping of the refraction sample;
# the transparent-blend ghost stays an open item. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(tone_mapping_harness
    tools/tone_mapping_harness.cpp)
target_include_directories(tone_mapping_harness PRIVATE include)
target_link_libraries(tone_mapping_harness PRIVATE linkpoint_base_stub_obj)

# anim_slerp_harness — mirror cycle 133 (Dec 4, 2026):
# .anim rotation interpolation (slerp) from Linkpoint-Android
# remote main 8b9d7f38 (parent 9ef900e7; AnimDecoder.kt +40/-1,
# AnimationPlayer.kt +2/-2, AnimationSlerpTest.kt +153 new, 7
# tests). The two pure helpers (lp_anim_slerp_quat +
# lp_anim_nlerp_quat) are computed for real by the stub; the
# harness vectors are the conformance suite the real .so must
# reproduce number-for-number — including the discriminator
# (slerp 22.5 deg vs nlerp ~21.6 deg at t=0.25 of a 90-degree
# turn), without which the harness could not prove the fix.
# No session verb here (the shell calls the pure helpers
# directly). Same standing as the other harnesses: a LINK
# CHECK ONLY. No Qt 6 build.
add_executable(anim_slerp_harness
    tools/anim_slerp_harness.cpp)
target_include_directories(anim_slerp_harness PRIVATE include)
target_link_libraries(anim_slerp_harness PRIVATE linkpoint_base_stub_obj)

# perf_harness — mirror cycle 136 (Dec 4, 2026):
# "perf: optimize memory management and texture sampling"
# from Linkpoint-Android remote main a3349b9a (parent
# 8b9d7f38). Memory-pressure trim order + budgets (24/6/12/4
# MiB, 192 decoded-mesh entries) + LRU eviction + the
# L-PERF-OOM-1 prune rule, the clamp-linear sampler for
# uRefractionMap + the surfaceChanged unbind/resize/rebind
# order, and the 128px avatar prefetch mip (16x heap
# saving) — all pure helpers computed for real by the stub;
# the two session verbs (lp_memory_trim +
# lp_avatar_prefetch_request) return LP_NOT_LINKED until
# the base export lands. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(perf_harness
    tools/perf_harness.cpp)
target_include_directories(perf_harness PRIVATE include)
target_link_libraries(perf_harness PRIVATE linkpoint_base_stub_obj)

# modernization_137_harness — mirror cycle 137 (Dec 4, 2026):
# linkpoint-pc remote main e044a841 ("Modernization
# 2026-12-04", parent 5f6bfc83). O3 login screen: saved
# profiles (sanitize / label / upsert / remove / load-count
# clamp) + Aditi/Kitely grid chips (picker order + c74
# SLurl switching) + LOGIN · 4010 title + fullscreen-capable
# 480 dp column cap; G-D1 diagnostics header dialog (8 live
# lines, honest NOT CONNECTED SimStats line); the O2 docked
# default flip (ON) + maximised open + live resize live in
# tools/o2_docked_harness.cpp (V-O2-1 re-pinned, V-O2-13
# added). All pure helpers computed for real by the stub;
# no new session verbs in this cycle. Same standing as the
# other harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(modernization_137_harness
    tools/modernization_137_harness.cpp)
target_include_directories(modernization_137_harness PRIVATE include)
target_link_libraries(modernization_137_harness PRIVATE linkpoint_base_stub_obj)

# o7a_slice1_harness — mirror cycle 138 (Dec 4, 2026):
# linkpoint-pc remote main be19cf5b ("Modernization pass 2:
# O7-a slice 1 (TOGGLE_HUD rename + alias, atomic layout
# save, saved viewport), ...", local twin c257520).
# ONLY slice 1: the TOGGLE_HUD rename + alias (V-O7-11),
# the atomic layout save (V-O7-7), the saved viewport
# (V-O7-8), the quit-in-Zen round-trip (V-O7-12), and the
# Linux window-geometry half of the saved viewport
# (position/size/maximised, XDG). All pure helpers computed
# for real by the stub; lp_layout_save_atomic is a local
# filesystem operation and runs for real too. Same standing
# as the other harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(o7a_slice1_harness
    tools/o7a_slice1_harness.cpp)
target_include_directories(o7a_slice1_harness PRIVATE include)
target_link_libraries(o7a_slice1_harness PRIVATE linkpoint_base_stub_obj)

# chat_modernisation_harness — mirror cycle 139 (Dec 4, 2026):
# linkpoint-pc remote main be19cf5b ("Modernization pass 2:
# ..., chat modernisation (@mentions, group snooze, torn-off
# IM), ...", local twin c257520). ONLY slice 2: @mentions
# (word-boundary detection, name forms, isMentionFor),
# per-group snooze (Catznip durations, v1 file, atomic
# save, XDG path) and the torn-off IM registry (detach /
# reattach / prune set logic). All pure helpers computed
# for real by the stub; the snooze save/load verbs are
# local filesystem operations and run for real too. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(chat_modernisation_harness
    tools/chat_modernisation_harness.cpp)
target_include_directories(chat_modernisation_harness PRIVATE include)
target_link_libraries(chat_modernisation_harness PRIVATE linkpoint_base_stub_obj)

# inventory_favourites_harness — mirror cycle 140 (Dec 4, 2026):
# linkpoint-pc remote main be19cf5b ("Modernization pass 2:
# ..., inventory favourites + filter tabs, ...", local twin
# c257520). ONLY slice 3: the 8 filter tabs (ALL / FAVOURITES
# / TEXTURES / OBJECTS / WEARABLES / MEDIA / SCRIPTS / OTHER),
# the family matcher, the tree filter (folders survive only
# on a kept item's path), and the per-install favourites set
# (v1 file, fail-open load, atomic save, XDG path). All pure
# helpers computed for real by the stub; the favourites
# save/load verbs are local filesystem operations and run
# for real too. Same standing as the other harnesses: a
# LINK CHECK ONLY. No Qt 6 build.
add_executable(inventory_favourites_harness
    tools/inventory_favourites_harness.cpp)
target_include_directories(inventory_favourites_harness PRIVATE include)
target_link_libraries(inventory_favourites_harness PRIVATE linkpoint_base_stub_obj)

# minimap_rings_harness — mirror cycle 141 (Dec 4, 2026):
# linkpoint-pc remote main be19cf5b ("Modernization pass 2:
# ..., minimap range rings + camera wedge, ...", local twin
# c257520). ONLY slice 4: the three chat-range rings
# (Whisper 10 m / Chat 20 m / Shout 100 m), the ring radius
# at a zoom span, the visible-rings filter, the camera
# bearing from the orbit camera's yaw (-yaw, 0 = north),
# the bearing point, and the camera FOV wedge (centre +
# two edge points at +/-30 deg, radius 0.55 x centre).
# All pure helpers computed for real by the stub; no
# session verb in this section. Same standing as the other
# harnesses: a LINK CHECK ONLY. No Qt 6 build.
add_executable(minimap_rings_harness
    tools/minimap_rings_harness.cpp)
target_include_directories(minimap_rings_harness PRIVATE include)
target_link_libraries(minimap_rings_harness PRIVATE linkpoint_base_stub_obj)

# adaptive_quality_harness — mirror cycle 142 (Dec 4, 2026):
# linkpoint-pc remote main be19cf5b ("Modernization pass 2:
# ..., adaptive quality (DeltaFPS), ...", local twin
# c257520). ONLY slice 5: the DeltaFPS controller
# (PcAdaptiveQualityController — LOW 24 / HIGH 55, 6 low
# samples to drop, 20 high samples to restore, 10-sample
# cooldown, never below level 0, never above the user's
# ceiling), the 7-level preset ladder (Low 64/500/0.75
# through Ultra 512/2500/4.0, RECOMMENDED = Mid), the
# View3DPanel sampler rule (frames * 1000 / max(1,
# elapsed), ~2/sec), and the AppConfig
# adaptiveQualityEnabled flag (default OFF). The
# controller + pure helpers are computed for real by the
# stub; the FPS sampler stays unwired until the Filament
# 3D view exists — no frame rate is ever guessed. Same
# standing as the other harnesses: a LINK CHECK ONLY.
# No Qt 6 build.
add_executable(adaptive_quality_harness
    tools/adaptive_quality_harness.cpp)
target_include_directories(adaptive_quality_harness PRIVATE include)
target_link_libraries(adaptive_quality_harness PRIVATE linkpoint_base_stub_obj)

# i18n_catalogue_harness — mirror cycle 143 (Dec 4, 2026):
# WinUI 3 shell bootstrap (linkpoint-pc remote main 9c58556e):
# the Qt Linguist catalogues i18n/linkpoint_{en,fr,ja}.ts, GENERATED
# by i18n/generate_ts.py from the U-63 core inventory (346 keys).
# Parses the three .ts files (no Qt, no lrelease on this VM), checks
# key sets / contexts identical, en source == translation, no empty
# values, {name} placeholder sets identical (G-U63-L2), the three
# pinned login-dialog values verbatim from the core table, and that
# src/LoginDialog.cpp really calls lpTr with those sources and
# src/main.cpp really installs the translator. Same standing as the
# other harnesses: a CATALOGUE CHECK ONLY. No Qt 6 build.
add_executable(i18n_catalogue_harness
    tools/i18n_catalogue_harness.cpp)
target_include_directories(i18n_catalogue_harness PRIVATE include)
target_link_libraries(i18n_catalogue_harness PRIVATE linkpoint_base_stub_obj)

# font_scale_harness — mirror cycle 144 (Dec 4, 2026):
# be19cf5b slice 6 whole-UI font scaling (PcUiFontScale):
# the pure scaled-size function + the whole-tree apply
# contract model (original-size capture on first pass, no
# compounding, SYSTEM restores exactly) + the text_scale
# persistence round-trip through the existing
# accessibility-settings file. The tree model is computed
# for real by the stub; the real Qt walk (QFont point-size
# walk over the whole session window) is specified, not
# built — no Qt 6 on this VM. Same standing as the other
# harnesses: a CONTRACT CHECK ONLY. No Qt 6 build.
add_executable(font_scale_harness
    tools/font_scale_harness.cpp)
target_include_directories(font_scale_harness PRIVATE include)
target_link_libraries(font_scale_harness PRIVATE linkpoint_base_stub_obj)

# o4_panels_harness — mirror cycle 145 (Dec 4, 2026):
# be19cf5b slice 7 (LAST slice) O4 panel migrations +
# PANELS launcher: the single 24-id migrated set (O2 10 +
# O4 pass-2 14), the launcher entries over an explicit
# builder set (registry order, bridge extras last —
# chat.im last), the "Close <title>" / title labels from
# the live state, the toggle (open closes, closed raises),
# the mute_list FLOATING default + raisability, the
# guarded-builder once-only cache, the launcher geometry
# (6, 6, 110, 26), and the LAUNCHER home in the V-O2-4
# chain (a closed migrated panel's home is the launcher).
# The O2 harness's V-O2-3 / V-O2-4 / V-O2-6 / V-O2-10
# vectors are updated to the same truth in this cycle.
# The pure decisions are computed for real by the stub;
# the real Qt widgets (QToolButton "PANELS ▾" + QMenu)
# are specified, not built — no Qt 6 on this VM. Same
# standing as the other harnesses: a CONTRACT CHECK ONLY.
# No Qt 6 build.
add_executable(o4_panels_harness
    tools/o4_panels_harness.cpp)
target_include_directories(o4_panels_harness PRIVATE include)
target_link_libraries(o4_panels_harness PRIVATE linkpoint_base_stub_obj)

# ci65_fix_harness — mirror cycle 151 (Dec 4, 2026):
# Android CI #65 fix (b5d51ec9): Gestures chip wiring (tool
# identity, active-tool query/set, gestures-sheet open state),
# procedural-pose factoring (proceduralLocalRotations +
# proceduralPelvisOffsetZ, factored out of computePose),
# bug-report sanitizeFileToken "_" collapse, and the
# diagnostics full-scene heading ("All Objects: N") + face
# line ("Face N:"). The pure helpers are computed for real by
# the stub; the stateful tool set fails honestly vs the stub;
# the real Qt widgets (Gestures chip + sheet) are specified,
# not built — no Qt 6 on this VM. Same standing as the other
# harnesses: a CONTRACT CHECK ONLY. No Qt 6 build.
add_executable(ci65_fix_harness
    tools/ci65_fix_harness.cpp)
target_include_directories(ci65_fix_harness PRIVATE include)
target_link_libraries(ci65_fix_harness PRIVATE linkpoint_base_stub_obj)

# anim_constraints_harness — mirror cycle 175 (Dec 5, 2026):
# Android e62cc9fb ".anim joint constraints — POINT/PLANE solver,
# player collection, rig FK apply (Phase 1)". The pure helpers
# (ease-window weight incl. the easeOutStop == 0 viewer quirk,
# clampRescale, shortest-arc, the skip predicate, the
# constraints-only-pose-is-non-null rule, the 86-byte decoder
# record) are computed for real by the stub; the stateful solve
# (chain shear + verlet relaxation + shortest-arc fixups +
# end-joint orientation preservation, chainLength-0 positional
# move, solve-after-FK + re-run FK) fails honestly
# base_not_linked — the solver lives in the Android trunk core
# and the base has NO exported C ABI yet. Same standing as the
# other harnesses: a CONTRACT CHECK ONLY. No Qt 6 build.
add_executable(anim_constraints_harness
    tools/anim_constraints_harness.cpp)
target_include_directories(anim_constraints_harness PRIVATE include)
target_link_libraries(anim_constraints_harness PRIVATE linkpoint_base_stub_obj)

# aurora_god_rays_harness — mirror cycle 181 (Dec 5, 2026):
# Android c6c98df0 "feat(graphics): add atmospheric aurora and
# god rays". The solver (AuroraAtmosphere.evaluate) is pure math
# over one EnvSample + one CameraPose and is computed FOR REAL by
# the stub (196 checks: the three trunk tests, exact frame goldens
# from an independent Python reference model, envelope edges, the
# water-fog density rules, the fog-sync hash goldens, argument
# validation). There is no session verb for this surface — the
# solver is stateless and the Filament material compile + uniform
# upload + scene add/remove is shell-side Qt/Filament code. Same
# standing as the other harnesses: a CONTRACT CHECK ONLY.
# No Qt 6 build, no Filament on this VM.
add_executable(aurora_god_rays_harness
    tools/aurora_god_rays_harness.cpp)
target_include_directories(aurora_god_rays_harness PRIVATE include)
target_link_libraries(aurora_god_rays_harness PRIVATE linkpoint_base_stub_obj)

# signer_gate_harness — mirror cycle 183 (Dec 5, 2026):
# Android 76a562ab "feat(update): signer-match gate before install
# (TeleFlip parity)". The digest functions (lp_update_sha256_hex,
# lp_update_signatures_match) fail honestly as LP_NOT_LINKED — the
# stub has no SHA-256 (same standing as the cycle-73 diagnostics
# fingerprint); the harness verifies the 7 trunk vectors' EXPECTED
# outcomes with a harness-local SHA-256 oracle (test-only, in the
# harness file) and verifies every contract call fails honestly vs
# the stub. The gate rule (failure message + proceed/delete
# decision) is pure and computed for real by the stub (41 checks).
# Same standing as the other harnesses: a CONTRACT CHECK ONLY.
# No Qt 6 build, no Filament on this VM, no package-signature
# verifier invented (see docs/SIGNER-GATE-PARAMETERS.md).
add_executable(signer_gate_harness
    tools/signer_gate_harness.cpp)
target_include_directories(signer_gate_harness PRIVATE include)
target_link_libraries(signer_gate_harness PRIVATE linkpoint_base_stub_obj)

# radar_parity_harness — mirror cycle 184 (Dec 5, 2026):
# Android c1c850b5 "feat(chat): add slash command support to
# composer" (Joe, 2026-12-05T21:53:03Z; shipped GREEN as
# v2.0.0.100). The pure functions (slash parser, teleport
# history, Auto-Pilot step + stop clamp, friend-rights clamp,
# teleport-to-avatar offset, home look-at, landmark-name
# defaults, map/radar coordinate mapping, hit test, aurora
# normal transform) are computed FOR REAL by the stub (125
# checks); every session verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a
# CONTRACT CHECK ONLY. No Qt 6 build, no Filament on this VM,
# no live leg (see docs/RADAR-PARITY-PARAMETERS.md).
add_executable(radar_parity_harness
    tools/radar_parity_harness.cpp)
target_include_directories(radar_parity_harness PRIVATE include)
target_link_libraries(radar_parity_harness PRIVATE linkpoint_base_stub_obj)

# pipeline_harness — mirror cycle 185 (Dec 5, 2026):
# Android c6c98df0 "feat(graphics): add atmospheric aurora and
# god rays" (pipeline remainder only; cycle 181 mirrored the
# aurora/god-rays half). The pure functions (spatial octree,
# adaptive frame governor, priority texture queue, render
# resource pool, texture streamer state machine, scene culler
# flat + indexed paths, texture / J2K helpers, background frame
# prep worker, local-light budgeter via the existing cycle-178
# functions) are computed FOR REAL by the stub (250 checks);
# the streamer has no fetcher (pumped tracks stay STREAMING)
# and the prep worker prepares synchronously on schedule() in
# the stub; every session verb fails honestly as LP_NOT_LINKED.
# Same standing as the other harnesses: a CONTRACT CHECK ONLY.
# No Qt 6 build, no Filament on this VM, no live leg (see
# docs/ADAPTIVE-PIPELINE-PARAMETERS.md).
add_executable(pipeline_harness
    tools/pipeline_harness.cpp)
target_include_directories(pipeline_harness PRIVATE include)
target_link_libraries(pipeline_harness PRIVATE linkpoint_base_stub_obj)

# joystick_harness — mirror cycle 338 (Dec 8, 2026):
# Android a60b1d1c movement preferences + VirtualTouchJoystick.
# The pure helpers (resolve, fromKey/key round-trips, discrete
# + analog dispatch mappings) are computed FOR REAL by the
# stub (71 checks); every session verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a
# CONTRACT CHECK ONLY. No Qt 6 build, no Filament on this VM,
# no live leg (see docs/C338-JOYSTICK-PARAMETERS.md).
add_executable(joystick_harness
    tools/joystick_harness.cpp)
target_include_directories(joystick_harness PRIVATE include)
target_link_libraries(joystick_harness PRIVATE linkpoint_base_stub_obj)

# d261_ao_harness — mirror cycle 339 (Dec 8, 2026):
# Android a60b1d1c D261 client-side Animation Overrider (landed
# AO surface, 13 slots, AoCodec, ClientAoController.evaluate).
# The pure helpers + the controller state machine are computed
# FOR REAL by the stub (160 checks); every session verb fails
# honestly as LP_NOT_LINKED. Same standing as the other
# harnesses: a CONTRACT CHECK ONLY. No Qt 6 build, no Filament
# on this VM, no live leg (see docs/C339-AO-PARAMETERS.md).
add_executable(d261_ao_harness
    tools/d261_ao_harness.cpp)
target_include_directories(d261_ao_harness PRIVATE include)
target_link_libraries(d261_ao_harness PRIVATE linkpoint_base_stub_obj)

# savedaccounts_harness — mirror cycle 341 (Dec 8, 2026):
# Android a60b1d1c SavedAccountProfiles (saved accounts on login).
# The pure companions (normalizedIdentity, codec encode/decode,
# is_selected, is_custom_start) are computed FOR REAL by the stub
# (120 checks); every session/file verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a CONTRACT
# CHECK ONLY. No Qt 6 build, no Filament on this VM, no live leg
# (see docs/C341-SAVEDACCOUNTS-PARAMETERS.md).
add_executable(savedaccounts_harness
    tools/savedaccounts_harness.cpp)
target_include_directories(savedaccounts_harness PRIVATE include)
target_link_libraries(savedaccounts_harness PRIVATE linkpoint_base_stub_obj)

# shopping_tools_harness — mirror cycle 342 (Dec 9, 2026):
# Android a60b1d1c InventoryShoppingToolsUi (Quick Unpacker +
# texture preview + notecard editor + wear folder). The pure
# companions (box name, titles, summaries, texture flip +
# zoom/pan clamps, notecard editor rules, wear filter + notice)
# are computed FOR REAL by the stub (136 checks); every session
# verb fails honestly as LP_NOT_LINKED. Same standing as the
# other harnesses: a CONTRACT CHECK ONLY. No Qt 6 build, no
# Filament on this VM, no live leg (see
# docs/C342-SHOPPING-TOOLS-PARAMETERS.md).
add_executable(shopping_tools_harness
    tools/shopping_tools_harness.cpp)
target_include_directories(shopping_tools_harness PRIVATE include)
target_link_libraries(shopping_tools_harness PRIVATE linkpoint_base_stub_obj)

# chatlog_harness — mirror cycle 340 (Dec 8, 2026):
# Android a60b1d1c ChatLogStore (chat-log filter + plain-text
# export). The pure companions (sanitizeKey, encode/decodeRecord,
# channels, filter, formatPlainTextExport) are computed FOR REAL by
# the stub (129 checks); every session/file verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a CONTRACT
# CHECK ONLY. No Qt 6 build, no Filament on this VM, no live leg
# (see docs/C340-CHATLOG-PARAMETERS.md).
add_executable(chatlog_harness
    tools/chatlog_harness.cpp)
target_include_directories(chatlog_harness PRIVATE include)
target_link_libraries(chatlog_harness PRIVATE linkpoint_base_stub_obj)

# presence_logs_harness — mirror cycle 343 (Dec 9, 2026):
# Android a60b1d1c PresenceAndLogsUi (presence chip + settings
# dialog + chat-log history sheet + alt-account switcher). The
# pure companions (status labels, fromKey, config defaults, active
# auto-reply text, anim swap, export filename, share subject,
# account key/label, sheet texts, auto-reply policy, record
# reversal) are computed FOR REAL by the stub (174 checks); every
# counted session verb fails honestly as LP_NOT_LINKED. Same
# standing as the other harnesses: a CONTRACT CHECK ONLY. No Qt 6
# build, no Filament on this VM, no live leg (see
# docs/C343-PRESENCE-LOGS-PARAMETERS.md).
add_executable(presence_logs_harness
    tools/presence_logs_harness.cpp)
target_include_directories(presence_logs_harness PRIVATE include)
target_link_libraries(presence_logs_harness PRIVATE linkpoint_base_stub_obj)

# quickprefs_harness — mirror cycle 344 (Dec 9, 2026):
# Android a60b1d1c QuickPrefsDrawer (presence quick bar + movement
# & controls + camera presets + sky presets + graphics sliders).
# The pure companions (drawer open/close, chip labels, hover clamp
# / snap / reset / sync rules, hover key + format, complexity step
# + label, draw UI range, camera rig defaults / reset / preset
# apply, sky preset params) are computed FOR REAL by the stub
# (229 checks); every counted session verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a CONTRACT
# CHECK ONLY. No Qt 6 build, no Filament on this VM, no live leg
# (see docs/C344-QUICKPREFS-PARAMETERS.md).
add_executable(quickprefs_harness
    tools/quickprefs_harness.cpp)
target_include_directories(quickprefs_harness PRIVATE include)
target_link_libraries(quickprefs_harness PRIVATE linkpoint_base_stub_obj)

# worldscreen_dispatch_harness — mirror cycle 346 (Dec 9, 2026):
# Android a60b1d1c WorldScreen rework, movement-dispatch half
# W1–W4 (state-change / 96 ms dispatch, 160 ms nav-key pulses,
# viewport focus helper, 220 ms DPad hold suppression). The pure
# companions (dispatch decision + yaw thresholds, axis/fast
# resolution, pulse map, DPad hold gate, focus gate) are computed
# FOR REAL by the stub (125 checks); every counted session verb
# fails honestly as LP_NOT_LINKED. Same standing as the other
# harnesses: a CONTRACT CHECK ONLY. No Qt 6 build, no Filament
# on this VM, no live leg (see
# docs/C346-WORLDSCREEN-DISPATCH-PARAMETERS.md).
add_executable(worldscreen_dispatch_harness
    tools/worldscreen_dispatch_harness.cpp)
target_include_directories(worldscreen_dispatch_harness PRIVATE include)
target_link_libraries(worldscreen_dispatch_harness PRIVATE linkpoint_base_stub_obj)

# worldscreen_chrome_harness — mirror cycle 347 (Dec 9, 2026):
# Android a60b1d1c WorldScreen rework, chrome half W5–W9
# (Compact Essentials Cockpit, movement pad + style toggle
# with the §10.5 NEUTRAL reset, Cam/Hover collapse, drawer
# mounts, chat-bar onMessageSent). The pure companions
# (AO label, tools-chip active rule, tools-item visibility,
# drawer mounts, pad gate/alpha, style-toggle + NEUTRAL
# reset, Cam/Hover transitions, zoom/hover steps, focus
# rule) are computed FOR REAL by the stub (140 checks);
# every counted session verb fails honestly as
# LP_NOT_LINKED. Same standing as the other harnesses: a
# CONTRACT CHECK ONLY. No Qt 6 build, no Filament on this
# VM, no live leg (see
# docs/C347-WORLDSCREEN-CHROME-PARAMETERS.md).
add_executable(worldscreen_chrome_harness
    tools/worldscreen_chrome_harness.cpp)
target_include_directories(worldscreen_chrome_harness PRIVATE include)
target_link_libraries(worldscreen_chrome_harness PRIVATE linkpoint_base_stub_obj)

# navchrome_harness — mirror cycle 348 (Dec 9, 2026):
# Android a60b1d1c 4-new-packs NavChrome branches
# (ThemedToolChrome / WorldChatBar geometry /
# AdaptiveSplitCockpit headerBg). The 19 pure resolvers
# (panel/chip/chat/split tables, all 12 chromes, geometry
# constants, invalid-input rules) are computed FOR REAL by
# the stub (469 checks); there are NO counted session verbs
# in this section — NavChrome is pure geometry. Same
# standing as the other harnesses: a CONTRACT CHECK ONLY.
# No Qt 6 build, no Filament on this VM, no live leg (see
# docs/C348-NAVCHROME-PARAMETERS.md).
add_executable(navchrome_harness
    tools/navchrome_harness.cpp)
target_include_directories(navchrome_harness PRIVATE include)
target_link_libraries(navchrome_harness PRIVATE linkpoint_base_stub_obj)

# settingsthemestyle_harness — mirror cycle 349 (Dec 9, 2026):
# Android a60b1d1c R1 SettingsThemeStyle 4-new-pack branches
# (listSpacing / buttonShape / badgeShape / PresetGroupHeaderStrip
# marker, all 12 chromes). The 4 pure helpers are computed FOR
# REAL by the stub (114 checks); there are NO counted session
# verbs in this section — SettingsThemeStyle is pure style
# tables. Same standing as the other harnesses: a CONTRACT CHECK
# ONLY. No Qt 6 build, no Filament on this VM, no live leg (see
# docs/C349-SETTINGSTHEMESTYLE-PARAMETERS.md).
add_executable(settingsthemestyle_harness
    tools/settingsthemestyle_harness.cpp)
target_include_directories(settingsthemestyle_harness PRIVATE include)
target_link_libraries(settingsthemestyle_harness PRIVATE linkpoint_base_stub_obj)

# peoplescreens_harness — mirror cycle 351 (Dec 9, 2026):
# Android a60b1d1c R3 PeopleScreens RadarScreen 4-pack style
# branches (scope Surface / frame / crosshairs / reticles /
# shout+say rings / heading cone + sweep rim). The pure
# helpers are computed FOR REAL by the stub (681 checks);
# there are NO counted session verbs in this section —
# PeopleScreens is pure style tables plus the CRT seam
# (D-C351-4). Same standing as the other harnesses: a
# CONTRACT CHECK ONLY. No Qt 6 build, no Filament on this
# VM, no live leg (see docs/C351-PEOPLESCREENS-PARAMETERS.md).
add_executable(peoplescreens_harness
    tools/peoplescreens_harness.cpp)
target_include_directories(peoplescreens_harness PRIVATE include)
target_link_libraries(peoplescreens_harness PRIVATE linkpoint_base_stub_obj)

# morescreens_harness — mirror cycle 352 (Dec 9, 2026):
# Android a60b1d1c R4 MoreScreens More-hub rework 4-pack style
# branches (MoreSection / MoreScreen enums, hub style tables,
# profile card + presence dot, quick tiles, section rows,
# settings-panel CRT args). The pure helpers are computed FOR
# REAL by the stub (873 checks); there are NO counted session
# verbs in this section — MoreScreens is pure hub metadata +
# style tables plus the CRT panel wiring (D-C352-4). Same
# standing as the other harnesses: a CONTRACT CHECK ONLY. No
# Qt 6 build, no Filament on this VM, no live leg (see
# docs/C352-MORESCREENS-PARAMETERS.md).
add_executable(morescreens_harness
    tools/morescreens_harness.cpp)
target_include_directories(morescreens_harness PRIVATE include)
target_link_libraries(morescreens_harness PRIVATE linkpoint_base_stub_obj)

# designpackshells_harness — mirror cycle 353 (Dec 9, 2026):
# Android a60b1d1c R5 DesignPackShells (NEW file, +991/-0) +
# Root 4-shell dispatch (+340/-41) + CRT riders (dispatch
# table, shell names / slots / geometry, CRT scanline
# overlay params, chevron strip, telemetry cells, Account
# Hub tags + presence dot). The pure helpers are computed
# FOR REAL by the stub (210 checks); there is ONE counted
# session verb in this section — lp_designpackshells_
# crt_set_host (ViewerHost.setCrtEffectsEnabled), which
# returns LP_NOT_LINKED until the export lands (D-C353-4).
# Same standing as the other harnesses: a CONTRACT CHECK
# ONLY. No Qt 6 build, no Filament on this VM, no live leg
# (see docs/C353-DESIGNPACKSHELLS-PARAMETERS.md).
add_executable(designpackshells_harness
    tools/designpackshells_harness.cpp)
target_include_directories(designpackshells_harness PRIVATE include)
target_link_libraries(designpackshells_harness PRIVATE linkpoint_base_stub_obj)

# c354_notecard_locomotion_harness — mirror cycle 354 (Dec 9, 2026):
# Android a60b1d1c D261 follow-ups: NotecardEncoder (Linden text
# version 2 envelope, encode-only, zero call sites on Android) +
# the locomotion feed (setMovement publish + followOwnAvatar
# pending-sit latch) that fills the cycle-339 LpD261AoLocomotion
# snapshot. The pure helpers are computed FOR REAL by the stub;
# there are ZERO counted session verbs in this section — the
# upload verbs are standing base gaps and are not declared
# (D-C354-3). Same standing as the other harnesses: a CONTRACT
# CHECK ONLY. No Qt 6 build, no Filament on this VM, no live leg
# (see docs/C354-NOTECARD-LOCOMOTION-PARAMETERS.md).
add_executable(c354_notecard_locomotion_harness
    tools/c354_notecard_locomotion_harness.cpp)
target_include_directories(c354_notecard_locomotion_harness PRIVATE include)
target_link_libraries(c354_notecard_locomotion_harness PRIVATE linkpoint_base_stub_obj)

# appearancepicker_harness — mirror cycle 350 (Dec 9, 2026):
# Android a60b1d1c R2 AppearancePicker wireframe preview
# 4-pack branches + live preview card (corner radius moves,
# 4 new wireframe branches, LiveDesignPreviewCard,
# FeaturedDesignCombosStrip, CRT switch row, section title /
# subtitle). The pure helpers are computed FOR REAL by the
# stub (259 checks); there are NO counted session verbs in
# this section — AppearancePicker is pure preview/style
# geometry plus a plain toggle struct. Same standing as the
# other harnesses: a CONTRACT CHECK ONLY. No Qt 6 build, no
# Filament on this VM, no live leg (see
# docs/C350-APPEARANCEPICKER-PARAMETERS.md).
add_executable(appearancepicker_harness
    tools/appearancepicker_harness.cpp)
target_include_directories(appearancepicker_harness PRIVATE include)
target_link_libraries(appearancepicker_harness PRIVATE linkpoint_base_stub_obj)

# activecontent_harness — mirror cycle 357 (Dec 9, 2026):
# Android a60b1d1c activeContent dispatcher (Tab enum +
# six-arm tab -> screen dispatch + content-slot rule +
# zen scaffold + split cockpit + keepWorldReady +
# auto-pilot banner rule + radar yaw/cone/defaults +
# More settings redirect). The pure helpers are computed
# FOR REAL by the stub (120 checks); there are ZERO
# counted session verbs in this section — every mount
# takes the host the shell already holds. Same standing
# as the other harnesses: a CONTRACT CHECK ONLY. No Qt 6
# build, no Filament on this VM, no live leg (see
# docs/C357-ACTIVECONTENT-PARAMETERS.md).
add_executable(activecontent_harness
    tools/activecontent_harness.cpp)
target_include_directories(activecontent_harness PRIVATE include)
target_link_libraries(activecontent_harness PRIVATE linkpoint_base_stub_obj)

# loginheader_harness — mirror cycle 358 (Dec 9, 2026):
# Android a60b1d1c LoginScreen NavChrome login headers
# (+87: PIP_BOY / STARGATE_COMMAND / LIQUID_GLASS /
# M3_EXPRESSIVE title + CRT badge + chevron strip + pill)
# + form containers (+60: per-pack Surface corner /
# border / surface / padding, inner spacing 12 dp) +
# CRT overlay mount (+3: Pip-Boy-only, crtEnabled).
# The pure helpers are computed FOR REAL by the stub
# (180 checks); there are ZERO counted session verbs
# in this section — the header / container / CRT mount
# are pure geometry read from the chrome + the crt
# state the shell already holds. Same standing as the
# other harnesses: a CONTRACT CHECK ONLY. No Qt 6
# build, no Filament on this VM, no live leg (see
# docs/C358-LOGINHEADER-PARAMETERS.md).
add_executable(loginheader_harness
    tools/loginheader_harness.cpp)
target_include_directories(loginheader_harness PRIVATE include)
target_link_libraries(loginheader_harness PRIVATE linkpoint_base_stub_obj)

# materials_harness — mirror cycle 369 (Dec 9, 2026):
# Android 853f4c00 materials/renderer half — depth culling +
# sky-dome clipping (FilamentRenderPolicy resolvers, sky dome
# 1050 m, layer visibility, GLES pipeline telemetry).
# The five resolvers + defaults + layer predicates + GLES
# telemetry are PURE and are computed FOR REAL by the stub;
# there is NO counted session verb in this section — the
# applied plans + renderer flags are shell-side Filament
# state (D-C369-1). Same standing as the other harnesses:
# a CONTRACT CHECK ONLY. No Qt 6 build, no Filament on
# this VM, no live leg (see docs/C369-MATERIALS-PARAMETERS.md).
add_executable(materials_harness
    tools/materials_harness.cpp)
target_include_directories(materials_harness PRIVATE include)
target_link_libraries(materials_harness PRIVATE linkpoint_base_stub_obj)

# c370_theme_harness — mirror cycle 370 (Dec 9, 2026):
# Android 853f4c00 theme-data half — 5 new palettes (56),
# 4 new layout packs + frutiger_aero merge (17), 12
# FEATURED_COMBOS, glass-effects predicate + toggle
# (pure data + default only, no session verb — D-C370-5).
# Same standing as the other harnesses: a CONTRACT CHECK
# ONLY. No Qt 6 build, no Filament on this VM, no live
# leg (see docs/C370-THEME-PARAMETERS.md).
add_executable(c370_theme_harness
    tools/c370_theme_harness.cpp)
target_include_directories(c370_theme_harness PRIVATE include)
target_link_libraries(c370_theme_harness PRIVATE linkpoint_base_stub_obj)

# sky_world_domain_harness — mirror cycle 414 (Dec 10, 2026):
# Android 96331384 sky elements device -> world vertex domain
# (nested camera-centred domes 1060/1050/1040/1030, priorities,
# refraction/cascade/scene-sync/particle policy resolvers).
# Pure helpers computed FOR REAL by the stub; NO session verb
# (D-C414-1). CONTRACT CHECK ONLY (see
# docs/C414-SKY-WORLD-DOMAIN-PARAMETERS.md).
add_executable(sky_world_domain_harness
    tools/sky_world_domain_harness.cpp)
target_include_directories(sky_world_domain_harness PRIVATE include)
target_link_libraries(sky_world_domain_harness PRIVATE linkpoint_base_stub_obj)

# camera_rig_coupling_harness — mirror cycle 415 (Dec 10, 2026):
# Android 96331384 CameraRig coupling (coupled Follow/Mouselook
# vs camera-only Free Orbit/Camera Pan, snap presets/custom
# angle, resolveMovementStep, resolveMono). Pure resolvers
# computed FOR REAL by the stub; NO session verb (D-C415-2).
# CONTRACT CHECK ONLY (see
# docs/C415-CAMERA-RIG-COUPLING-PARAMETERS.md).
add_executable(camera_rig_coupling_harness
    tools/camera_rig_coupling_harness.cpp)
target_include_directories(camera_rig_coupling_harness PRIVATE include)
target_link_libraries(camera_rig_coupling_harness PRIVATE linkpoint_base_stub_obj)

# render_stats_hud_harness — mirror cycle 416 (Dec 10, 2026):
# Android b3e3f113 compact render-stats HUD toggle (Prefs
# show_render_stats default off, else-if(showRenderStats)
# strip gate, World Tools Stats chip clearing both toggles,
# DeveloperSettings copy). Pure resolvers computed FOR REAL
# by the stub; NO persistence/session verb (D-C416-1).
# CONTRACT CHECK ONLY (see
# docs/C416-RENDER-STATS-HUD-PARAMETERS.md).
add_executable(render_stats_hud_harness
    tools/render_stats_hud_harness.cpp)
target_include_directories(render_stats_hud_harness PRIVATE include)
target_link_libraries(render_stats_hud_harness PRIVATE linkpoint_base_stub_obj)

# cinematic_look_harness — mirror cycle 417 (Dec 10, 2026):
# Android 087c87c7 CinematicLook core contract
# (PhotoLookFilter presets, ToneMapperCurve,
# StudioBackdropMode, grade/DOF resolve with clamps, CoC
# scale, strict 0.02 active thresholds). Pure resolvers
# computed FOR REAL by the stub; NO persistence/session
# verb (D-C417-1). CONTRACT CHECK ONLY (see
# docs/C417-CINEMATIC-LOOK-PARAMETERS.md).
add_executable(cinematic_look_harness
    tools/cinematic_look_harness.cpp)
target_include_directories(cinematic_look_harness PRIVATE include)
target_link_libraries(cinematic_look_harness PRIVATE linkpoint_base_stub_obj)

# mfa_hardening_harness — mirror cycle 418 (Dec 10, 2026):
# Android PR64 e46dd861 MFA hardening (sanitizeMfaToken
# whitespace/NBSP/dash stripping cap 32, reason->error_code
# fallback, rejectedCode, remember=false hash clear, field
# visibility + input filter + canSubmit gate, account-change
# clearing, "Verify & Log in"). Pure resolvers over Unicode
# codepoints computed FOR REAL by the stub; NO
# session/persistence verb (D-C418-1). CONTRACT CHECK ONLY
# (see docs/C418-MFA-HARDENING-PARAMETERS.md).
add_executable(mfa_hardening_harness
    tools/mfa_hardening_harness.cpp)
target_include_directories(mfa_hardening_harness PRIVATE include)
target_link_libraries(mfa_hardening_harness PRIVATE linkpoint_base_stub_obj)

# voice_parity_harness — mirror cycle 419 (Dec 10, 2026):
# Android PR62 facb66d0 WebRTC voice parity (TURN cache +
# updateIceServers before remote SDP, gather-continually,
# one ICE retry, 10 Hz spatial poses with GlobalPos/Heading
# exact math, spatial auto-rejoin across crossings/parcels,
# reactive + moderator mute, live processing track swap).
# Pure policy resolvers computed FOR REAL by the stub; NO
# session/peer/audio verb (D-C419-1). CONTRACT CHECK ONLY
# (see docs/C419-VOICE-PARITY-PARAMETERS.md).
add_executable(voice_parity_harness
    tools/voice_parity_harness.cpp)
target_include_directories(voice_parity_harness PRIVATE include)
target_link_libraries(voice_parity_harness PRIVATE linkpoint_base_stub_obj)

# wearable_resolution_harness — mirror cycle 420 (Dec 10, 2026):
# Android d9639795 wearable type/slot resolution (WearableType
# 0..16, link unwrapping, effective asset type, resolveWearable
# Slot order/fallbacks, COF stale/take-off/save decisions,
# wearFolder classify + 0x80 attach point). Pure resolvers
# computed FOR REAL by the stub; NO session/circuit verb
# (D-C420-1). CONTRACT CHECK ONLY
# (see docs/C420-WEARABLE-RESOLUTION-PARAMETERS.md).
add_executable(wearable_resolution_harness
    tools/wearable_resolution_harness.cpp)
target_include_directories(wearable_resolution_harness PRIVATE include)
target_link_libraries(wearable_resolution_harness PRIVATE linkpoint_base_stub_obj)

# wearable_reconciliation_harness — mirror cycle 421 (Dec 10,
# 2026): Android d5c1e82b wearable reconciliation delta onto
# cycle 420 (session resolveWearableType AT_LINK branch,
# isBodyPartItem clause, takeOffOrDetach pre-refusal + no
# double take-off, unresolved-link NULL_UUID, COF snapshot
# scan). Pure resolvers computed FOR REAL by the stub; NO
# session/circuit verb (D-C421-1). CONTRACT CHECK ONLY
# (see docs/C421-WEARABLE-RECONCILIATION-PARAMETERS.md).
add_executable(wearable_reconciliation_harness
    tools/wearable_reconciliation_harness.cpp)
target_include_directories(wearable_reconciliation_harness PRIVATE include)
target_link_libraries(wearable_reconciliation_harness PRIVATE linkpoint_base_stub_obj)

# agent_wearables_cof_sync_harness — mirror cycle 422
# (Dec 10, 2026): Android 16c129fb PR #69 delta on
# PR #59 (mandatory body parts, RLVa names, serial
# resets, decode truncation guard, resolveLinkedItem
# synthesis, link-create AIS/UDP routing, COF mutex
# plan, detach routing, save-outfit worn pass). Pure
# resolvers computed FOR REAL by the stub; NO
# session/circuit/AIS verb (D-C422-2). CONTRACT CHECK
# ONLY (see docs/C422-AGENT-WEARABLES-COF-SYNC-PARAMETERS.md).
add_executable(agent_wearables_cof_sync_harness
    tools/agent_wearables_cof_sync_harness.cpp)
target_include_directories(agent_wearables_cof_sync_harness PRIVATE include)
target_link_libraries(agent_wearables_cof_sync_harness PRIVATE linkpoint_base_stub_obj)

# agent_wearables_foundation_harness — mirror cycle 423
# (Dec 10, 2026): Android 46ea14d6 PR #59 foundation
# audit (Low 381/382/383 wire+encode, inbound worn-map
# replacement, request/transmit/appearance ordering,
# wearItem + slot takeOff gates, RLVa layer predicates,
# worn-display derivation). Pure resolvers computed
# FOR REAL by the stub; NO session/circuit verb
# (D-C423-2). CONTRACT CHECK ONLY (see
# docs/C423-AGENT-WEARABLES-FOUNDATION-PARAMETERS.md).
add_executable(agent_wearables_foundation_harness
    tools/agent_wearables_foundation_harness.cpp)
target_include_directories(agent_wearables_foundation_harness PRIVATE include)
target_link_libraries(agent_wearables_foundation_harness PRIVATE linkpoint_base_stub_obj)

# network_handover_harness — mirror cycle 424
# (Dec 10, 2026): Android cd1ee016 PR #72 network
# handover recovery / cancellable login+teleport
# (RECONNECTING state, generation/snapshot, circuit
# rebind, EventQueue/caps supervision, watchdog probe,
# teleport deadline/late-packet guards, cancel plans,
# redaction, disconnect notice). Pure resolvers
# computed FOR REAL by the stub; NO socket/HTTP/
# session verb (D-C424-1). CONTRACT CHECK ONLY (see
# docs/C424-NETWORK-HANDOVER-PARAMETERS.md).
add_executable(network_handover_harness
    tools/network_handover_harness.cpp)
target_include_directories(network_handover_harness PRIVATE include)
target_link_libraries(network_handover_harness PRIVATE linkpoint_base_stub_obj)

# notecard_bc1_harness — mirror cycle 425 (Dec 10,
# 2026): linkpoint-base ecf69357 BC-1 canonical
# notecard codec (encode NO CR normalization, decode
# CRLF->LF lone CR kept, dead CR-normalizing twin
# superseded, Kotlin toIntOrNull/decodeToString
# corners). Pure byte functions computed FOR REAL by
# the stub; NO session/capability verb (D-C425-4).
# CONTRACT CHECK ONLY (see
# docs/C425-NOTECARD-BC1-PARAMETERS.md).
add_executable(notecard_bc1_harness
    tools/notecard_bc1_harness.cpp)
target_include_directories(notecard_bc1_harness PRIVATE include)
target_link_libraries(notecard_bc1_harness PRIVATE linkpoint_base_stub_obj)

# background_session_harness — mirror cycle 426
# (Dec 10, 2026): Android e2584fd5 sub-chunk A background
# session / notifications / auto-relogin (defaults
# ON/ON/OFF/ON, <=10 tries 3s at "last", memory-only
# retained secret, tray/freedesktop translation). Pure
# resolvers computed FOR REAL by the stub; NO tray/
# session/socket verb (D-C426-1). CONTRACT CHECK ONLY
# (see docs/C426-BACKGROUND-SESSION-PARAMETERS.md).
add_executable(background_session_harness
    tools/background_session_harness.cpp)
target_include_directories(background_session_harness PRIVATE include)
target_link_libraries(background_session_harness PRIVATE linkpoint_base_stub_obj)

# renderer_crash_safety_harness — mirror cycle 427
# (Dec 10, 2026): Android e2584fd5 sub-chunk B renderer
# crash-safety (#71 refused material-destroy re-queue,
# #51 camera-inside-alpha glass hide, effective VRAM
# budget 64..1024 MB + 40% heap cap, #50 breadcrumb
# dedupe). Pure resolvers computed FOR REAL by the stub;
# NO renderer/session/socket verb (D-C427-1). CONTRACT
# CHECK ONLY (see
# docs/C427-RENDERER-CRASH-SAFETY-PARAMETERS.md).
add_executable(renderer_crash_safety_harness
    tools/renderer_crash_safety_harness.cpp)
target_include_directories(renderer_crash_safety_harness PRIVATE include)
target_link_libraries(renderer_crash_safety_harness PRIVATE linkpoint_base_stub_obj)

# safe_list_item_harness — mirror cycle 428
# (Dec 10, 2026): Android e2584fd5 sub-chunk C #55
# SafeListItem sweep + raw-ListItem source-scan ban.
# Pure resolvers computed FOR REAL by the stub; NO
# Qt/session/socket verb (D-C428-1). CONTRACT CHECK
# ONLY (see docs/C428-SAFE-LIST-ITEM-PARAMETERS.md).
add_executable(safe_list_item_harness
    tools/safe_list_item_harness.cpp)
target_include_directories(safe_list_item_harness PRIVATE include)
target_link_libraries(safe_list_item_harness PRIVATE linkpoint_base_stub_obj)

# gpu_skinning_harness — mirror cycle 429
# (Dec 10, 2026): Android PR73 bc125f74 GPU skinning
# alpha/BoM/fullbright/Bento + dynamic VB churn.
# Pure resolvers computed FOR REAL by the stub; NO
# Qt/Filament/session/socket verb (D-C429-1). CONTRACT
# CHECK ONLY (see
# docs/C429-GPU-SKINNING-PARAMETERS.md).
add_executable(gpu_skinning_harness
    tools/gpu_skinning_harness.cpp)
target_include_directories(gpu_skinning_harness PRIVATE include)
target_link_libraries(gpu_skinning_harness PRIVATE linkpoint_base_stub_obj)

# capability_gone_harness — mirror cycle 430
# (Dec 10, 2026): Android 4fb59a32 seed/ExtEnvironment
# 404/410 = capability-gone, not retryable. Pure resolvers
# computed FOR REAL by the stub; NO Qt/session/HTTP/socket
# verb (D-C430-1). CONTRACT CHECK ONLY (see
# docs/C430-CAPABILITY-GONE-PARAMETERS.md).
add_executable(capability_gone_harness
    tools/capability_gone_harness.cpp)
target_include_directories(capability_gone_harness PRIVATE include)
target_link_libraries(capability_gone_harness PRIVATE linkpoint_base_stub_obj)

# seed_reuse_handover_harness — mirror cycle 431
# (Dec 10, 2026): Android PR87 d51a1c19 never re-POST a
# consumed seed capability, fail fast on permanent 4xx,
# escalate failed UDP rebind cleanly. Pure resolvers
# computed FOR REAL by the stub; NO Qt/session/HTTP/socket
# verb (D-C431-1). CONTRACT CHECK ONLY (see
# docs/C431-SEED-REUSE-HANDOVER-PARAMETERS.md).
add_executable(seed_reuse_handover_harness
    tools/seed_reuse_handover_harness.cpp)
target_include_directories(seed_reuse_handover_harness PRIVATE include)
target_link_libraries(seed_reuse_handover_harness PRIVATE linkpoint_base_stub_obj)

# inventory_skip_harness — mirror cycle 432
# (Dec 10, 2026): Android 4c662201 skip ID-less inventory
# records instead of failing the fetch; bug title
# code+category only. Pure resolvers computed FOR REAL by
# the stub; NO Qt/session/HTTP/socket verb (D-C432-1).
# CONTRACT CHECK ONLY (see
# docs/C432-INVENTORY-SKIP-PARAMETERS.md).
add_executable(inventory_skip_harness
    tools/inventory_skip_harness.cpp)
target_include_directories(inventory_skip_harness PRIVATE include)
target_link_libraries(inventory_skip_harness PRIVATE linkpoint_base_stub_obj)

# map_search_teleport_harness — mirror cycle 433
# (Dec 10, 2026): Android PR74 d7d60550 interactive
# grid-aware world map, search inspector teleports,
# safe slash teleports. Pure resolvers computed FOR
# REAL by the stub; NO Qt/session/HTTP/socket verb
# (D-C433-1). CONTRACT CHECK ONLY (see
# docs/C433-MAP-SEARCH-TELEPORT-PARAMETERS.md).
add_executable(map_search_teleport_harness
    tools/map_search_teleport_harness.cpp)
target_include_directories(map_search_teleport_harness PRIVATE include)
target_link_libraries(map_search_teleport_harness PRIVATE linkpoint_base_stub_obj)

# notification_center_harness — mirror cycle 434
# (Dec 10, 2026): Android PR76 f8a07de4 persistent
# notification center drawer, LoadURL, script debit
# caution modal. Pure resolvers computed FOR REAL by
# the stub; NO Qt/session/HTTP/socket/browser verb
# (D-C434-1). CONTRACT CHECK ONLY (see
# docs/C434-NOTIFICATION-CENTER-PARAMETERS.md).
add_executable(notification_center_harness
    tools/notification_center_harness.cpp)
target_include_directories(notification_center_harness PRIVATE include)
target_link_libraries(notification_center_harness PRIVATE linkpoint_base_stub_obj)

# predictive_preload_offload_harness — mirror cycle 435
# (Dec 10, 2026): Android PR77 74c8420e offload +
# spatially index PredictiveTexturePreloader off UI
# thread. Pure resolvers computed FOR REAL by the stub;
# NO Qt/thread/session/HTTP/socket/GPU verb (D-C435-1).
# CONTRACT CHECK ONLY (see
# docs/C435-PREDICTIVE-PRELOAD-OFFLOAD-PARAMETERS.md).
add_executable(predictive_preload_offload_harness
    tools/predictive_preload_offload_harness.cpp)
target_include_directories(predictive_preload_offload_harness PRIVATE include)
target_link_libraries(predictive_preload_offload_harness PRIVATE linkpoint_base_stub_obj)

# mcp_bridge_lifecycle_harness — mirror cycle 436
# (Dec 10, 2026): Android PR80 ea44e024 FGS timeout
# + McpBridgeService lifecycle. Pure resolvers
# computed FOR REAL by the stub; NO Qt/thread/
# session/HTTP/socket verb (D-C436-1).
# CONTRACT CHECK ONLY (see
# docs/C436-MCP-BRIDGE-LIFECYCLE-PARAMETERS.md).
add_executable(mcp_bridge_lifecycle_harness
    tools/mcp_bridge_lifecycle_harness.cpp)
target_include_directories(mcp_bridge_lifecycle_harness PRIVATE include)
target_link_libraries(mcp_bridge_lifecycle_harness PRIVATE linkpoint_base_stub_obj)

# swapchain_lifecycle_harness — mirror cycle 437
# (Dec 10, 2026): Android PR81 97376346 bounded
# SwapChain teardown + beginFrame gating (issue
# 36). Stateful coordinator model computed FOR
# REAL by the stub; NO Qt/Filament/Vulkan/thread/
# timer verb (D-C437-1).
# CONTRACT CHECK ONLY (see
# docs/C437-SWAPCHAIN-LIFECYCLE-PARAMETERS.md).
add_executable(swapchain_lifecycle_harness
    tools/swapchain_lifecycle_harness.cpp)
target_include_directories(swapchain_lifecycle_harness PRIVATE include)
target_link_libraries(swapchain_lifecycle_harness PRIVATE linkpoint_base_stub_obj)

# weather_precip_harness — mirror cycle 438
# (Dec 11, 2026): Android PR63 e3118ece
# weather_precip.mat GLSL ES 3.00 fix (issue 47):
# flipUV false, vertex material.uv0/uv1,
# active->dropActive. Pure audit/eval computed FOR
# REAL by the stub; NO Qt/Filament/Vulkan/GPU verb
# (D-C438-4). CONTRACT CHECK ONLY (see
# docs/C438-WEATHER-PRECIP-PARAMETERS.md).
add_executable(weather_precip_harness
    tools/weather_precip_harness.cpp)
target_include_directories(weather_precip_harness PRIVATE include)
target_link_libraries(weather_precip_harness PRIVATE linkpoint_base_stub_obj)

# filament_upload_seam_harness — mirror cycle 439
# (Dec 11, 2026): Android PR58 e66ea600
# FilamentTextureUploads sole PixelBufferDescriptor
# seam + ToneMapper glow grading. Pure plans/guard
# audit computed FOR REAL by the stub; NO Qt/
# Filament/Vulkan/GPU verb (D-C439-3). CONTRACT
# CHECK ONLY (see
# docs/C439-FILAMENT-UPLOAD-SEAM-PARAMETERS.md).
add_executable(filament_upload_seam_harness
    tools/filament_upload_seam_harness.cpp)
target_include_directories(filament_upload_seam_harness PRIVATE include)
target_link_libraries(filament_upload_seam_harness PRIVATE linkpoint_base_stub_obj)

# water_material_driver_harness — mirror cycle 440
# (Dec 11, 2026): Android PR61 cd40b9cb shared
# WaterMaterialDriver deduping region/prim water.
# Pure state/plans computed FOR REAL by the stub;
# NO Qt/Filament/Vulkan/GPU verb (D-C440-3).
# CONTRACT CHECK ONLY (see
# docs/C440-WATER-MATERIAL-DRIVER-PARAMETERS.md).
add_executable(water_material_driver_harness
    tools/water_material_driver_harness.cpp)
target_include_directories(water_material_driver_harness PRIVATE include)
target_link_libraries(water_material_driver_harness PRIVATE linkpoint_base_stub_obj)

# filament_renderer_safety_harness — mirror cycle 441
# (Dec 11, 2026): Android PR70 3e699e62 Filament
# MaterialInstance/texture/shadow-cascade crash
# prevention. Pure plans computed FOR REAL by the
# stub; NO Qt/Filament/Vulkan/GPU verb (D-C441-2).
# CONTRACT CHECK ONLY (see
# docs/C441-FILAMENT-RENDERER-SAFETY-PARAMETERS.md).
add_executable(filament_renderer_safety_harness
    tools/filament_renderer_safety_harness.cpp)
target_include_directories(filament_renderer_safety_harness PRIVATE include)
target_link_libraries(filament_renderer_safety_harness PRIVATE linkpoint_base_stub_obj)

# cpu_evict_staging_harness — mirror cycle 442
# (Dec 11, 2026): Android PR60 0cb89702 evict
# uploaded CPU copies + stage flips via
# textureStagingPool. Pure plans computed FOR
# REAL by the stub; NO Qt/Filament/Vulkan/GLES
# verb (D-C442-1). CONTRACT CHECK ONLY (see
# docs/C442-CPU-EVICT-STAGING-PARAMETERS.md).
add_executable(cpu_evict_staging_harness
    tools/cpu_evict_staging_harness.cpp)
target_include_directories(cpu_evict_staging_harness PRIVATE include)
target_link_libraries(cpu_evict_staging_harness PRIVATE linkpoint_base_stub_obj)

# scene_dirty_motion_harness — mirror cycle 443
# (Dec 11, 2026): Android PR66 43b637ee SceneStore
# dirty scans + structural/motion version split.
# Pure store/plans computed FOR REAL by the stub;
# NO Qt/Filament/Vulkan/GLES verb (D-C443-2).
# CONTRACT CHECK ONLY (see
# docs/C443-SCENE-DIRTY-MOTION-PARAMETERS.md).
add_executable(scene_dirty_motion_harness
    tools/scene_dirty_motion_harness.cpp)
target_include_directories(scene_dirty_motion_harness PRIVATE include)
target_link_libraries(scene_dirty_motion_harness PRIVATE linkpoint_base_stub_obj)

# narrow_row_migration_harness — mirror cycle 444
# (Dec 11, 2026): Android PR68 dfa9fe26 first narrow-row
# migrations residual (C428 budgets/ban credited).
# Pure row specs/plans computed FOR REAL by the stub;
# NO Qt/session/socket verb (D-C444-1). CONTRACT CHECK
# ONLY (see docs/C444-NARROW-ROW-MIGRATION-PARAMETERS.md).
add_executable(narrow_row_migration_harness
    tools/narrow_row_migration_harness.cpp)
target_include_directories(narrow_row_migration_harness PRIVATE include)
target_link_libraries(narrow_row_migration_harness PRIVATE linkpoint_base_stub_obj)

# mcp_core_harness — mirror cycle 445 (Dec 11, 2026):
# Android 5959400e sub-chunk A core MCP relay/protocol/
# policy. Pure plans computed FOR REAL by the stub;
# NO Qt/socket verb (D-C445-1). CONTRACT CHECK ONLY
# (see docs/C445-MCP-CORE-PARAMETERS.md).
add_executable(mcp_core_harness
    tools/mcp_core_harness.cpp)
target_include_directories(mcp_core_harness PRIVATE include)
target_link_libraries(mcp_core_harness PRIVATE linkpoint_base_stub_obj)

# mcp_app_shell_harness — mirror cycle 446 (Dec 11, 2026):
# Android 5959400e sub-chunk B MCP app-shell (relay
# client, test runner, session bridge, service residual,
# ViewerHost MCP surface). Pure plans computed FOR REAL
# by the stub; NO Qt/socket verb (D-C446-1). CONTRACT
# CHECK ONLY (see docs/C446-MCP-APP-SHELL-PARAMETERS.md).
add_executable(mcp_app_shell_harness
    tools/mcp_app_shell_harness.cpp)
target_include_directories(mcp_app_shell_harness PRIVATE include)
target_link_libraries(mcp_app_shell_harness PRIVATE linkpoint_base_stub_obj)

# mcp_ui_data_harness — mirror cycle 447 (Dec 11, 2026):
# Android 5959400e sub-chunk C MCP UI/data + D teleport
# history/inventory link contract. Pure plans computed
# FOR REAL by the stub; NO Qt/socket verb (D-C447-1).
# CONTRACT CHECK ONLY (see
# docs/C447-MCP-UI-DATA-PARAMETERS.md).
add_executable(mcp_ui_data_harness
    tools/mcp_ui_data_harness.cpp)
target_include_directories(mcp_ui_data_harness PRIVATE include)
target_link_libraries(mcp_ui_data_harness PRIVATE linkpoint_base_stub_obj)

# d_residual_harness — mirror cycle 448 (Dec 11, 2026):
# Android 5959400e sub-chunk D residual (Models
# WornWearable/recentLocations, Hud, LlMesh, SceneStore,
# WorldPicker, renderer twins, HudRenderer, GLES
# skinning). Pure plans computed FOR REAL by the stub;
# NO Qt/Filament/GL verb (D-C448-1). CONTRACT CHECK
# ONLY (see docs/C448-D-RESIDUAL-PARAMETERS.md).
add_executable(d_residual_harness
    tools/d_residual_harness.cpp)
target_include_directories(d_residual_harness PRIVATE include)
target_link_libraries(d_residual_harness PRIVATE linkpoint_base_stub_obj)

# e_test_vectors_harness — mirror cycle 449 (Dec 11, 2026):
# Android 5959400e sub-chunk E tests-only exact vectors
# (outfit/mesh/HUD/picker, MCP residual, prefs/catalog,
# .mat scans, inventory links, banner, codec/filter).
# Pure plans computed FOR REAL by the stub; NO
# Qt/socket/session verb (D-C449-2). CONTRACT CHECK
# ONLY (see docs/C449-E-TEST-VECTORS-PARAMETERS.md).
add_executable(e_test_vectors_harness
    tools/e_test_vectors_harness.cpp)
target_include_directories(e_test_vectors_harness PRIVATE include)
target_link_libraries(e_test_vectors_harness PRIVATE linkpoint_base_stub_obj)

# build_manifest_harness — mirror cycle 451 (Dec 11, 2026):
# lands the cycle-450 build-manifest audit (sole
# CMakeLists.txt, unique targets, target refs, AUTOMOC
# Q_OBJECT headers) as checks, plus the C449 canonical
# audit-redaction form. Reads the manifest from the repo
# root; NO Qt build is claimed (Qt 6 absent on this VM).
# CONTRACT CHECK ONLY (see
# docs/C451-BUILD-MANIFEST-PARAMETERS.md).
add_executable(build_manifest_harness
    tools/build_manifest_harness.cpp)
target_include_directories(build_manifest_harness PRIVATE include)
target_link_libraries(build_manifest_harness PRIVATE linkpoint_base_stub_obj)

# version_metadata_harness — mirror cycle 452
# (Dec 11, 2026): version/release-metadata integrity
# audit. Canonical shell version = CMake project
# VERSION, stamped as LINKPOINT_VERSION; no hardcoded
# copies in shell sources; login sends viewer_version;
# .desktop Version= is the spec version. Reads the
# real files from the repo root; NO Qt build claimed.
# CONTRACT CHECK ONLY (see
# docs/C452-VERSION-METADATA-PARAMETERS.md).
add_executable(version_metadata_harness
    tools/version_metadata_harness.cpp)
target_include_directories(version_metadata_harness PRIVATE include)
target_link_libraries(version_metadata_harness PRIVATE linkpoint_base_stub_obj)

# xml_support_harness — mirror cycle 453
# (Dec 11, 2026): Android PR #90 XmlSupport XXE
# consolidation. Shell has no XML parser; XmlGuard.h
# pins the guard-first rule for future Qt XML wiring.
# Reads real files from the repo root; NO Qt build
# claimed. CONTRACT CHECK ONLY (see
# docs/C453-XML-SUPPORT-PARAMETERS.md).
add_executable(xml_support_harness
    tools/xml_support_harness.cpp)
target_include_directories(xml_support_harness PRIVATE include)
target_link_libraries(xml_support_harness PRIVATE linkpoint_base_stub_obj)

# pose_coordination_harness — mirror cycle 454
# (Dec 11, 2026): Android PR #112 pose/rigged-skinning
# unification. No avatar/renderer surface in src/ yet;
# PoseCoordination.h pins the one-coordinator rules
# Qt-free. Reads real files from the repo root; NO Qt
# build claimed. CONTRACT CHECK ONLY (see
# docs/C454-POSE-RIGGED-UNIFY-PARAMETERS.md).
add_executable(pose_coordination_harness
    tools/pose_coordination_harness.cpp)
target_include_directories(pose_coordination_harness PRIVATE include)
target_link_libraries(pose_coordination_harness PRIVATE linkpoint_base_stub_obj)

# http_response_cap_harness — mirror cycle 455
# (Dec 11, 2026): Android PR #113 per-request HTTP
# response byte caps. No HTTP surface in src/ yet;
# HttpResponseCap.h pins the bounded readers Qt-free.
# Reads real files from the repo root; NO Qt build
# claimed. CONTRACT CHECK ONLY (see
# docs/C455-HTTP-RESPONSE-CAP-PARAMETERS.md).
add_executable(http_response_cap_harness
    tools/http_response_cap_harness.cpp)
target_include_directories(http_response_cap_harness PRIVATE include)
target_link_libraries(http_response_cap_harness PRIVATE linkpoint_base_stub_obj)

# rlva_engine_harness — mirror cycle 456
# (Dec 11, 2026): Android PR #114 RLVa #RLV shared
# folders/gates/camera clamp/vision sphere. No Qt/
# session/inventory/renderer surface in src/ yet;
# RlvaEngine.h pins the exact logic Qt-free. Reads
# real files from the repo root; NO Qt build
# claimed. CONTRACT CHECK ONLY (see
# docs/C456-RLVA-PARAMETERS.md).
add_executable(rlva_engine_harness
    tools/rlva_engine_harness.cpp)
target_include_directories(rlva_engine_harness PRIVATE include)
target_link_libraries(rlva_engine_harness PRIVATE linkpoint_base_stub_obj)

# localization_catalog_harness — mirror cycle 457A
# (Dec 11, 2026): Android PR #115 localization sub-chunk A
# (catalog + coverage guardrail + plurals/format/fallback;
# call sites 457B). LocalizationCatalog.h pins the exact
# policy Qt-free; U-63 346-key catalog credited separate.
# Reads real files from repo root; NO Qt build claimed.
# CONTRACT CHECK ONLY (see
# docs/C457-LOCALIZATION-CATALOG-PARAMETERS.md).
add_executable(localization_catalog_harness
    tools/localization_catalog_harness.cpp)
target_include_directories(localization_catalog_harness PRIVATE include)
target_link_libraries(localization_catalog_harness PRIVATE linkpoint_base_stub_obj)

# localization_call_sites_harness — mirror cycle 458
# (Dec 11, 2026): Android PR #115 localization sub-chunk B
# (457B call-site migration). LocalizationCallSites.h pins
# the Qt scan analogue + .ts import manifest + tr() domain
# context + XDG order + mnemonics Qt-free; credits 457A
# 8d3af766/record 772bb748. Reads real src/ from repo root;
# NO Qt build claimed. CONTRACT CHECK ONLY (see
# docs/C458-LOCALIZATION-CALL-SITES-PARAMETERS.md).
add_executable(localization_call_sites_harness
    tools/localization_call_sites_harness.cpp)
target_include_directories(localization_call_sites_harness PRIVATE include)
target_link_libraries(localization_call_sites_harness PRIVATE linkpoint_base_stub_obj)

# math_harness — mirror cycle 459 (Dec 11, 2026):
# Android PR #116 centralized 3D math (Math.kt +
# MathTest). Math.h pins exact semantics Qt-free;
# aurora smoothstep deduped onto it. Reads real
# stub/CMake from repo root; NO Qt build claimed.
# CONTRACT CHECK ONLY (see
# docs/C459-MATH-PARAMETERS.md).
add_executable(math_harness
    tools/math_harness.cpp)
target_include_directories(math_harness PRIVATE include)
target_link_libraries(math_harness PRIVATE linkpoint_base_stub_obj)

# inventory_streaming_harness — mirror cycle 461:
# Android PR #117A core streaming/CRC/buy. Qt-free
# contract; NO Qt build claimed (docs/C461-*).
add_executable(inventory_streaming_harness
    tools/inventory_streaming_harness.cpp)
target_include_directories(inventory_streaming_harness PRIVATE include)
target_link_libraries(inventory_streaming_harness PRIVATE linkpoint_base_stub_obj)

# shopping_sheets_harness — mirror cycle 463:
# Android PR #117B shopping sheets / safe unpack UI
# over c461 core. Qt-free contract; NO Qt build
# claimed (docs/C463-*).
add_executable(shopping_sheets_harness
    tools/shopping_sheets_harness.cpp)
target_include_directories(shopping_sheets_harness PRIVATE include)
target_link_libraries(shopping_sheets_harness PRIVATE linkpoint_base_stub_obj)

# search_actions_harness — mirror cycle 464:
# Android PR #118 parcel/event/group search actions
# + group modal over c433. Qt-free contract; NO Qt
# build claimed (docs/C464-*).
add_executable(search_actions_harness
    tools/search_actions_harness.cpp)
target_include_directories(search_actions_harness PRIVATE include)
target_link_libraries(search_actions_harness PRIVATE linkpoint_base_stub_obj)

# agent_position_harness — mirror cycle 465:
# Android PR #119 agentPosition decouple. Qt-free
# contract; NO Qt build claimed (docs/C465-*).
add_executable(agent_position_harness
    tools/agent_position_harness.cpp)
target_include_directories(agent_position_harness PRIVATE include)
target_link_libraries(agent_position_harness PRIVATE linkpoint_base_stub_obj)

# material_freshness_harness — mirror cycle 466:
# Android PR #120 pre-compile + freshness. Qt-free
# contract; NO Qt build claimed (docs/C466-*).
add_executable(material_freshness_harness
    tools/material_freshness_harness.cpp)
target_include_directories(material_freshness_harness PRIVATE include)
target_link_libraries(material_freshness_harness PRIVATE linkpoint_base_stub_obj)

# gltf_pbr_shadow_harness — mirror cycle 467:
# Android PR #121 glTF PBR + PCF shadows. Qt-free
# contract; NO Qt build claimed (docs/C467-*).
add_executable(gltf_pbr_shadow_harness
    tools/gltf_pbr_shadow_harness.cpp)
target_include_directories(gltf_pbr_shadow_harness PRIVATE include)
target_link_libraries(gltf_pbr_shadow_harness PRIVATE linkpoint_base_stub_obj)

# shell_chrome_harness — mirror cycle 468:
# Android PR #122 ShellChromeState/ThemedToolPanel. Qt-free
# contract; NO Qt build claimed (docs/C468-*).
add_executable(shell_chrome_harness
    tools/shell_chrome_harness.cpp)
target_include_directories(shell_chrome_harness PRIVATE include)
target_link_libraries(shell_chrome_harness PRIVATE linkpoint_base_stub_obj)

# endpoint_policy_harness — mirror cycle 469:
# Android PR #296 SSRF/login-redirect/HTTPS. Qt-free
# contract; NO Qt build claimed (docs/C469-*).
add_executable(endpoint_policy_harness
    tools/endpoint_policy_harness.cpp)
target_include_directories(endpoint_policy_harness PRIVATE include)
target_link_libraries(endpoint_policy_harness PRIVATE linkpoint_base_stub_obj)

# system_dialog_harness — mirror cycle 470:
# Android PR #236 SystemDialog sheet / CSUB registry.
# Qt-free contract; NO Qt build claimed (docs/C470-*).
add_executable(system_dialog_harness
    tools/system_dialog_harness.cpp)
target_include_directories(system_dialog_harness PRIVATE include)
target_link_libraries(system_dialog_harness PRIVATE linkpoint_base_stub_obj)

# async_material_preload_harness — mirror cycle 471:
# Android PR #295 async material preload / staged init.
# Qt-free contract; NO Qt build claimed (docs/C471-*).
add_executable(async_material_preload_harness
    tools/async_material_preload_harness.cpp)
target_include_directories(async_material_preload_harness PRIVATE include)
target_link_libraries(async_material_preload_harness PRIVATE linkpoint_base_stub_obj)

# hud_slot_coordinator_harness — mirror cycle 472:
# Android PR #238 HUD slot coordinator / themed chrome.
# Qt-free contract; NO Qt build claimed (docs/C472-*).
add_executable(hud_slot_coordinator_harness
    tools/hud_slot_coordinator_harness.cpp)
target_include_directories(hud_slot_coordinator_harness PRIVATE include)
target_link_libraries(hud_slot_coordinator_harness PRIVATE linkpoint_base_stub_obj)

# inventory_tabs_harness — mirror cycle 473:
# Android PR #190 inventory tabs/filters/sharing/properties/crawler.
# Qt-free contract; NO Qt build claimed (docs/C473-*).
add_executable(inventory_tabs_harness
    tools/inventory_tabs_harness.cpp)
target_include_directories(inventory_tabs_harness PRIVATE include)
target_link_libraries(inventory_tabs_harness PRIVATE linkpoint_base_stub_obj)

# build_studio_picker_harness — mirror cycle 475:
# Android PR #306 Build Studio picker + batch PBR commits.
# Qt-free contract; NO Qt build claimed (docs/C475-*).
add_executable(build_studio_picker_harness
    tools/build_studio_picker_harness.cpp)
target_include_directories(build_studio_picker_harness PRIVATE include)
target_link_libraries(build_studio_picker_harness PRIVATE linkpoint_base_stub_obj)

# wearable_link_fetch_harness — mirror cycle 476:
# Android PR #144 shape code zero + FetchInventory2 links.
# Qt-free contract; NO Qt build claimed (docs/C476-*).
add_executable(wearable_link_fetch_harness
    tools/wearable_link_fetch_harness.cpp)
target_include_directories(wearable_link_fetch_harness PRIVATE include)
target_link_libraries(wearable_link_fetch_harness PRIVATE linkpoint_base_stub_obj)

# entity_a11y_harness — mirror cycle 477:
# Android PR #182 entity controls/badges/radar markers.
# Qt-free contract; NO Qt build claimed (docs/C477-*).
add_executable(entity_a11y_harness
    tools/entity_a11y_harness.cpp)
target_include_directories(entity_a11y_harness PRIVATE include)
target_link_libraries(entity_a11y_harness PRIVATE linkpoint_base_stub_obj)

# design_tokens_harness — mirror cycle 478:
# Android PR #235 design-token codegen / 62x21 catalogue.
# Qt-free contract; NO Qt build claimed (docs/C478-*).
add_executable(design_tokens_harness
    tools/design_tokens_harness.cpp)
target_include_directories(design_tokens_harness PRIVATE include)
target_link_libraries(design_tokens_harness PRIVATE linkpoint_base_stub_obj)

# ssa_shape_save_harness — mirror cycle 479:
# Android PR #304 SSA shape save + live bake status.
# Qt-free contract; NO Qt build claimed (docs/C479-*).
add_executable(ssa_shape_save_harness
    tools/ssa_shape_save_harness.cpp)
target_include_directories(ssa_shape_save_harness PRIVATE include)
target_link_libraries(ssa_shape_save_harness PRIVATE linkpoint_base_stub_obj)

# ais_batch_cof_harness — mirror cycle 480:
# Android PR #259 AISv3 batch links + bounded COF sync.
# Qt-free contract; NO Qt build claimed (docs/C480-*).
add_executable(ais_batch_cof_harness
    tools/ais_batch_cof_harness.cpp)
target_include_directories(ais_batch_cof_harness PRIVATE include)
target_link_libraries(ais_batch_cof_harness PRIVATE linkpoint_base_stub_obj)

# monotonic_ping_pause_harness — mirror cycle 481:
# Android PR #233 monotonic circuit pings + AgentPause.
# Qt-free contract; NO Qt build claimed (docs/C481-*).
add_executable(monotonic_ping_pause_harness
    tools/monotonic_ping_pause_harness.cpp)
target_include_directories(monotonic_ping_pause_harness PRIVATE include)
target_link_libraries(monotonic_ping_pause_harness PRIVATE linkpoint_base_stub_obj)

# voice_incoming_call_harness — mirror cycle 482:
# Android PR #217 incoming voice calls + mic persistence
# (PR #199 tooling-only, fell through).
# Qt-free contract; NO Qt build claimed (docs/C482-*).
add_executable(voice_incoming_call_harness
    tools/voice_incoming_call_harness.cpp)
target_include_directories(voice_incoming_call_harness PRIVATE include)
target_link_libraries(voice_incoming_call_harness PRIVATE linkpoint_base_stub_obj)

# inventory_parent_index_harness — mirror cycle 483:
# Android PR #194 inventory parent index + batch sort
# (PR #197 tooling-only, fell through).
# Qt-free contract; NO Qt build claimed (docs/C483-*).
add_executable(inventory_parent_index_harness
    tools/inventory_parent_index_harness.cpp)
target_include_directories(inventory_parent_index_harness PRIVATE include)
target_link_libraries(inventory_parent_index_harness PRIVATE linkpoint_base_stub_obj)

# world_hud_slots_harness — mirror cycle 484:
# Android PR #278 slot-managed World HUD + tool hub.
# Qt-free contract; NO Qt build claimed (docs/C484-*).
add_executable(world_hud_slots_harness
    tools/world_hud_slots_harness.cpp)
target_include_directories(world_hud_slots_harness PRIVATE include)
target_link_libraries(world_hud_slots_harness PRIVATE linkpoint_base_stub_obj)

# chat_links_harness — mirror cycle 485:
# Android PR #276 inline chat links + read-cursor unread.
# Qt-free contract; NO Qt build claimed (docs/C485-*).
add_executable(chat_links_harness
    tools/chat_links_harness.cpp)
target_include_directories(chat_links_harness PRIVATE include)
target_link_libraries(chat_links_harness PRIVATE linkpoint_base_stub_obj)

# shape_editor_harness — mirror cycle 486:
# Android PR #223 already-mirrored, fell through to
# PR #192 shape editor + categorized visual params.
# Qt-free contract; NO Qt build claimed (docs/C486-*).
add_executable(shape_editor_harness
    tools/shape_editor_harness.cpp)
target_include_directories(shape_editor_harness PRIVATE include)
target_link_libraries(shape_editor_harness PRIVATE linkpoint_base_stub_obj)

# localization_restore_harness — mirror cycle 487:
# owed PR #223 delta (keys/plural/ratchet) after
# #192 verify-already. Qt-free; NO Qt build claimed
# (docs/C487-*).
add_executable(localization_restore_harness
    tools/localization_restore_harness.cpp)
target_include_directories(localization_restore_harness PRIVATE include)
target_link_libraries(localization_restore_harness PRIVATE linkpoint_base_stub_obj)

# appearance_wire_harness — mirror cycle 488: PR #148
# appearance wire / legacy bake / decode guards.
# Qt-free; NO Qt build claimed (docs/C488-*).
add_executable(appearance_wire_harness
    tools/appearance_wire_harness.cpp)
target_include_directories(appearance_wire_harness PRIVATE include)
target_link_libraries(appearance_wire_harness PRIVATE linkpoint_base_stub_obj)

# destructive_guard_harness — mirror cycle 490: PR #177a
# confirm-destructive + 5s Undo. Qt-free; NO Qt claimed.
add_executable(destructive_guard_harness
    tools/destructive_guard_harness.cpp)
target_include_directories(destructive_guard_harness PRIVATE include)
target_link_libraries(destructive_guard_harness PRIVATE linkpoint_base_stub_obj)

# parcel_admin_gate_harness — mirror cycle 491: PR #177b
# parcel-admin gating. Qt-free; NO Qt claimed.
add_executable(parcel_admin_gate_harness
    tools/parcel_admin_gate_harness.cpp)
target_include_directories(parcel_admin_gate_harness PRIVATE include)
target_link_libraries(parcel_admin_gate_harness PRIVATE linkpoint_base_stub_obj)

# snapshot_preview_harness — mirror cycle 492: PR #301
# snapshot preview + J2K Photo Album. Qt-free; NO Qt claimed.
add_executable(snapshot_preview_harness
    tools/snapshot_preview_harness.cpp)
target_include_directories(snapshot_preview_harness PRIVATE include)
target_link_libraries(snapshot_preview_harness PRIVATE linkpoint_base_stub_obj)

# outfit_actions_harness — mirror cycle 493: PR #149
# link-aware outfit actions + typed results. Qt-free.
add_executable(outfit_actions_harness
    tools/outfit_actions_harness.cpp)
target_include_directories(outfit_actions_harness PRIVATE include)
target_link_libraries(outfit_actions_harness PRIVATE linkpoint_base_stub_obj)

# merge_queue_guardrails_harness — mirror cycle 494:
# PR #264 bounded Merge Queue guardrails. Qt-free.
add_executable(merge_queue_guardrails_harness
    tools/merge_queue_guardrails_harness.cpp)
target_include_directories(merge_queue_guardrails_harness PRIVATE include)
target_link_libraries(merge_queue_guardrails_harness PRIVATE linkpoint_base_stub_obj)

# inventory_fetch_fallback_harness — mirror cycle 495:
# PR #159 AIS->UDP inventory fallback + breaker. Qt-free.
add_executable(inventory_fetch_fallback_harness
    tools/inventory_fetch_fallback_harness.cpp)
target_include_directories(inventory_fetch_fallback_harness PRIVATE include)
target_link_libraries(inventory_fetch_fallback_harness PRIVATE linkpoint_base_stub_obj)

# hover_height_preferences_harness — mirror cycle 496:
# PR #232 AgentPreferences hover height. Qt-free.
add_executable(hover_height_preferences_harness
    tools/hover_height_preferences_harness.cpp)
target_include_directories(hover_height_preferences_harness PRIVATE include)
target_link_libraries(hover_height_preferences_harness PRIVATE linkpoint_base_stub_obj)

# live_regions_panel_focus_harness — mirror cycle 497:
# PR #268 live regions + panel focus. Qt-free.
add_executable(live_regions_panel_focus_harness
    tools/live_regions_panel_focus_harness.cpp)
target_include_directories(live_regions_panel_focus_harness PRIVATE include)
target_link_libraries(live_regions_panel_focus_harness PRIVATE linkpoint_base_stub_obj)

# flow_reflow_harness — mirror cycle 498:
# PR #257 FlowRow reflow/overflow/scroll. Qt-free.
add_executable(flow_reflow_harness
    tools/flow_reflow_harness.cpp)
target_include_directories(flow_reflow_harness PRIVATE include)
target_link_libraries(flow_reflow_harness PRIVATE linkpoint_base_stub_obj)

# recent_give_harness — mirror cycle 499:
# PR #280 Recent tab/chips/Give. Qt-free.
add_executable(recent_give_harness
    tools/recent_give_harness.cpp)
target_include_directories(recent_give_harness PRIVATE include)
target_link_libraries(recent_give_harness PRIVATE linkpoint_base_stub_obj)

# inventory_batch_fetch_harness — mirror cycle 500:
# PR #291 batched FetchInventoryDescendents2 + BFS. Qt-free.
add_executable(inventory_batch_fetch_harness
    tools/inventory_batch_fetch_harness.cpp)
target_include_directories(inventory_batch_fetch_harness PRIVATE include)
target_link_libraries(inventory_batch_fetch_harness PRIVATE linkpoint_base_stub_obj)

# avatar_version_cache_harness — mirror cycle 501:
# PR #292 avatar BoM/ARC/VisualParams version cache. Qt-free.
add_executable(avatar_version_cache_harness
    tools/avatar_version_cache_harness.cpp)
target_include_directories(avatar_version_cache_harness PRIVATE include)
target_link_libraries(avatar_version_cache_harness PRIVATE linkpoint_base_stub_obj)

# login_seed_caps_harness — mirror cycle 503:
# Android ce10de8b login/seed/EventQueue caps. Qt-free.
add_executable(login_seed_caps_harness
    tools/login_seed_caps_harness.cpp)
target_include_directories(login_seed_caps_harness PRIVATE include)
target_link_libraries(login_seed_caps_harness PRIVATE linkpoint_base_stub_obj)

# mouselook_pitch_harness — mirror cycle 504:
# Android PR #324 mouselook pitch normalization. Qt-free.
add_executable(mouselook_pitch_harness
    tools/mouselook_pitch_harness.cpp)
target_include_directories(mouselook_pitch_harness PRIVATE include)
target_link_libraries(mouselook_pitch_harness PRIVATE linkpoint_base_stub_obj)

# dns_pinning_harness — mirror cycle 505:
# Android PR #369 DNS-rebinding pinning. Qt-free.
add_executable(dns_pinning_harness
    tools/dns_pinning_harness.cpp)
target_include_directories(dns_pinning_harness PRIVATE include)
target_link_libraries(dns_pinning_harness PRIVATE linkpoint_base_stub_obj)

# login_reply_limit_harness — mirror cycle 506:
# Android PR #376 login HTTP reply size limit. Qt-free.
add_executable(login_reply_limit_harness
    tools/login_reply_limit_harness.cpp)
target_include_directories(login_reply_limit_harness PRIVATE include)
target_link_libraries(login_reply_limit_harness PRIVATE linkpoint_base_stub_obj)

# disconnect_ordering_harness — mirror cycle 507:
# Android PR #380 disconnect ordering. Qt-free.
add_executable(disconnect_ordering_harness
    tools/disconnect_ordering_harness.cpp)
target_include_directories(disconnect_ordering_harness PRIVATE include)
target_link_libraries(disconnect_ordering_harness PRIVATE linkpoint_base_stub_obj)

# texture_compression_harness — mirror cycle 508:
# Android PR #391 ASTC/ETC2 texture compression. Qt-free.
add_executable(texture_compression_harness
    tools/texture_compression_harness.cpp)
target_include_directories(texture_compression_harness PRIVATE include)
target_link_libraries(texture_compression_harness PRIVATE linkpoint_base_stub_obj)

# thermal_headroom_harness — mirror cycle 509:
# Android PR #389 thermal headroom (fall-through from #316). Qt-free.
add_executable(thermal_headroom_harness
    tools/thermal_headroom_harness.cpp)
target_include_directories(thermal_headroom_harness PRIVATE include)
target_link_libraries(thermal_headroom_harness PRIVATE linkpoint_base_stub_obj)

# focus_ring_harness — mirror cycle 510:
# Android PR #368 focus-ring look tokens. Qt-free.
add_executable(focus_ring_harness
    tools/focus_ring_harness.cpp)
target_include_directories(focus_ring_harness PRIVATE include)
target_link_libraries(focus_ring_harness PRIVATE linkpoint_base_stub_obj)

# press_hold_joystick_harness — mirror cycle 511:
# Android PR #372 press-hold/keyboard joystick. Qt-free.
add_executable(press_hold_joystick_harness
    tools/press_hold_joystick_harness.cpp)
target_include_directories(press_hold_joystick_harness PRIVATE include)
target_link_libraries(press_hold_joystick_harness PRIVATE linkpoint_base_stub_obj)

# background_notifications_harness — mirror cycle 512:
# Android PR #382 background notifications. Qt-free.
add_executable(background_notifications_harness
    tools/background_notifications_harness.cpp)
target_include_directories(background_notifications_harness PRIVATE include)
target_link_libraries(background_notifications_harness PRIVATE linkpoint_base_stub_obj)

# picture_in_picture_harness — mirror cycle 513:
# Android PR #390 picture-in-picture. Qt-free.
add_executable(picture_in_picture_harness
    tools/picture_in_picture_harness.cpp)
target_include_directories(picture_in_picture_harness PRIVATE include)
target_link_libraries(picture_in_picture_harness PRIVATE linkpoint_base_stub_obj)

# ssao_policy_harness — mirror cycle 514:
# Android PR #386 SSAO slice. Qt-free.
add_executable(ssao_policy_harness
    tools/ssao_policy_harness.cpp)
target_include_directories(ssao_policy_harness PRIVATE include)
target_link_libraries(ssao_policy_harness PRIVATE linkpoint_base_stub_obj)

# anti_aliasing_policy_harness — mirror cycle 515:
# Android PR #386 AA slice. Qt-free.
add_executable(anti_aliasing_policy_harness
    tools/anti_aliasing_policy_harness.cpp)
target_include_directories(anti_aliasing_policy_harness PRIVATE include)
target_link_libraries(anti_aliasing_policy_harness PRIVATE linkpoint_base_stub_obj)

# ssr_policy_harness — mirror cycle 516:
# Android PR #386 SSR slice. Qt-free.
add_executable(ssr_policy_harness
    tools/ssr_policy_harness.cpp)
target_include_directories(ssr_policy_harness PRIVATE include)
target_link_libraries(ssr_policy_harness PRIVATE linkpoint_base_stub_obj)

# event_queue_backoff_harness — mirror cycle 517:
# Android PR #378 EQ backoff slice. Qt-free.
add_executable(event_queue_backoff_harness
    tools/event_queue_backoff_harness.cpp)
target_include_directories(event_queue_backoff_harness PRIVATE include)
target_link_libraries(event_queue_backoff_harness PRIVATE linkpoint_base_stub_obj)

# presence_snapshot_harness — mirror cycle 518:
# Android PR #393 presence snapshot slice. Qt-free.
add_executable(presence_snapshot_harness
    tools/presence_snapshot_harness.cpp)
target_include_directories(presence_snapshot_harness PRIVATE include)
target_link_libraries(presence_snapshot_harness PRIVATE linkpoint_base_stub_obj)

# lit_transparent_blend_harness — mirror cycle 519:
# Android PR #392 lit blend slice. Qt-free.
add_executable(lit_transparent_blend_harness
    tools/lit_transparent_blend_harness.cpp)
target_include_directories(lit_transparent_blend_harness PRIVATE include)
target_link_libraries(lit_transparent_blend_harness PRIVATE linkpoint_base_stub_obj)

# audio_focus_harness — mirror cycle 520:
# Android PR #387 audio focus slice. Qt-free.
add_executable(audio_focus_harness
    tools/audio_focus_harness.cpp)
target_include_directories(audio_focus_harness PRIVATE include)
target_link_libraries(audio_focus_harness PRIVATE linkpoint_base_stub_obj)

# rebind_dialog_input_harness — mirror cycle 521:
# Android PR #346 rebind dialog input slice. Qt-free.
add_executable(rebind_dialog_input_harness
    tools/rebind_dialog_input_harness.cpp)
target_include_directories(rebind_dialog_input_harness PRIVATE include)
target_link_libraries(rebind_dialog_input_harness PRIVATE linkpoint_base_stub_obj)

# buy_land_covenant_error_harness — mirror cycle 522:
# Android PR #366 BuyLand covenant error slice. Qt-free.
add_executable(buy_land_covenant_error_harness
    tools/buy_land_covenant_error_harness.cpp)
target_include_directories(buy_land_covenant_error_harness PRIVATE include)
target_link_libraries(buy_land_covenant_error_harness PRIVATE linkpoint_base_stub_obj)

# text_field_error_harness — mirror cycle 523:
# Android PR #359 ThemedTextField errorMessage. Qt-free.
add_executable(text_field_error_harness
    tools/text_field_error_harness.cpp)
target_include_directories(text_field_error_harness PRIVATE include)
target_link_libraries(text_field_error_harness PRIVATE linkpoint_base_stub_obj)

# texture_upload_budget_harness — mirror cycle 524:
# Android PR #359 stray nanoClock slice. Qt-free.
add_executable(texture_upload_budget_harness
    tools/texture_upload_budget_harness.cpp)
target_include_directories(texture_upload_budget_harness PRIVATE include)
target_link_libraries(texture_upload_budget_harness PRIVATE linkpoint_base_stub_obj)

# camera_bookmark_harness — mirror cycle 525:
# camera-bookmark codec catch-up (PR #264/mac494). Qt-free.
add_executable(camera_bookmark_harness
    tools/camera_bookmark_harness.cpp)
target_include_directories(camera_bookmark_harness PRIVATE include)
target_link_libraries(camera_bookmark_harness PRIVATE linkpoint_base_stub_obj)

# voice_mirror_lifecycle_harness — mirror cycle 526:
# Android PR #346 VoiceController residual. Qt-free.
add_executable(voice_mirror_lifecycle_harness
    tools/voice_mirror_lifecycle_harness.cpp)
target_include_directories(voice_mirror_lifecycle_harness PRIVATE include)
target_link_libraries(voice_mirror_lifecycle_harness PRIVATE linkpoint_base_stub_obj)

# hud_layout_slots_harness — mirror cycle 528:
# Android PR #347 measured HUD layout slots. Qt-free.
add_executable(hud_layout_slots_harness
    tools/hud_layout_slots_harness.cpp)
target_include_directories(hud_layout_slots_harness PRIVATE include)
target_link_libraries(hud_layout_slots_harness PRIVATE linkpoint_base_stub_obj)

# asset_blacklist_harness — mirror cycle 529:
# Android PR #388 derender/blacklist. Qt-free.
add_executable(asset_blacklist_harness
    tools/asset_blacklist_harness.cpp)
target_include_directories(asset_blacklist_harness PRIVATE include)
target_link_libraries(asset_blacklist_harness PRIVATE linkpoint_base_stub_obj)

# wearable_codec_harness — mirror cycle 530:
# Android PR #332 canonical LLWearable codec. Qt-free.
add_executable(wearable_codec_harness
    tools/wearable_codec_harness.cpp)
target_include_directories(wearable_codec_harness PRIVATE include)
target_link_libraries(wearable_codec_harness PRIVATE linkpoint_base_stub_obj)

# shape_editor_state_harness — mirror cycle 531:
# Android PR #379 unified shape editor state. Qt-free.
add_executable(shape_editor_state_harness
    tools/shape_editor_state_harness.cpp)
target_include_directories(shape_editor_state_harness PRIVATE include)
target_link_libraries(shape_editor_state_harness PRIVATE linkpoint_base_stub_obj)

# chat_direct_reply_harness — mirror cycle 532:
# Android PR #381 chat notification inline direct reply. Qt-free.
add_executable(chat_direct_reply_harness
    tools/chat_direct_reply_harness.cpp)
target_include_directories(chat_direct_reply_harness PRIVATE include)
target_link_libraries(chat_direct_reply_harness PRIVATE linkpoint_base_stub_obj)

# sit_pause_handover_harness — mirror cycle 533:
# Android PR #373 sit-latch clock, pause parity, handover coalescing. Qt-free.
add_executable(sit_pause_handover_harness
    tools/sit_pause_handover_harness.cpp)
target_include_directories(sit_pause_handover_harness PRIVATE include)
target_link_libraries(sit_pause_handover_harness PRIVATE linkpoint_base_stub_obj)

# world_tool_host_harness — mirror cycle 534:
# Android PR #370 docked viewport / flat modal tool hosts. Qt-free.
add_executable(world_tool_host_harness
    tools/world_tool_host_harness.cpp)
target_include_directories(world_tool_host_harness PRIVATE include)
target_link_libraries(world_tool_host_harness PRIVATE linkpoint_base_stub_obj)

# bake_wearables_cas_harness — mirror cycle 536:
# Android PR #382 appearance-bake/wearables CAS slice. Qt-free.
add_executable(bake_wearables_cas_harness
    tools/bake_wearables_cas_harness.cpp)
target_include_directories(bake_wearables_cas_harness PRIVATE include)
target_link_libraries(bake_wearables_cas_harness PRIVATE linkpoint_base_stub_obj)

# voice_detach_session_harness — mirror cycle 537:
# Android PR #381 VoiceController detach slice. Qt-free.
add_executable(voice_detach_session_harness
    tools/voice_detach_session_harness.cpp)
target_include_directories(voice_detach_session_harness PRIVATE include)
target_link_libraries(voice_detach_session_harness PRIVATE linkpoint_base_stub_obj)

# bom_revision_takeoff_harness — mirror cycle 538:
# Android PR #379 BoM/revision/per-item remainder. Qt-free.
add_executable(bom_revision_takeoff_harness
    tools/bom_revision_takeoff_harness.cpp)
target_include_directories(bom_revision_takeoff_harness PRIVATE include)
target_link_libraries(bom_revision_takeoff_harness PRIVATE linkpoint_base_stub_obj)

# overlay_alert_live_regions_harness — mirror cycle 539:
# Android PR #358 overlay pane + alert-toast live regions. Qt-free.
add_executable(overlay_alert_live_regions_harness
    tools/overlay_alert_live_regions_harness.cpp)
target_include_directories(overlay_alert_live_regions_harness PRIVATE include)
target_link_libraries(overlay_alert_live_regions_harness PRIVATE linkpoint_base_stub_obj)

# texture_slot_registry_harness — mirror cycle 540:
# Android PR #329 texture slot registry / BoM baking. Qt-free.
add_executable(texture_slot_registry_harness
    tools/texture_slot_registry_harness.cpp)
target_include_directories(texture_slot_registry_harness PRIVATE include)
target_link_libraries(texture_slot_registry_harness PRIVATE linkpoint_base_stub_obj)

# parent_frame_harness — mirror cycle 541:
# Android PR #341 parent-frame handling. Qt-free.
add_executable(parent_frame_harness
    tools/parent_frame_harness.cpp)
target_include_directories(parent_frame_harness PRIVATE include)
target_link_libraries(parent_frame_harness PRIVATE linkpoint_base_stub_obj)

# simulator_gate_harness — mirror cycle 542:
# Android PR #374 simulator-controls gating. Qt-free.
add_executable(simulator_gate_harness
    tools/simulator_gate_harness.cpp)
target_include_directories(simulator_gate_harness PRIVATE include)
target_link_libraries(simulator_gate_harness PRIVATE linkpoint_base_stub_obj)

# local_sim_auto_start_harness — mirror cycle 543:
# Android PR #363 passwordless local-simulator auto-start. Qt-free.
add_executable(local_sim_auto_start_harness
    tools/local_sim_auto_start_harness.cpp)
target_include_directories(local_sim_auto_start_harness PRIVATE include)
target_link_libraries(local_sim_auto_start_harness PRIVATE linkpoint_base_stub_obj)

# look_primitives_harness — mirror cycle 544:
# Android PR #345 semantic look primitives. Qt-free.
add_executable(look_primitives_harness
    tools/look_primitives_harness.cpp)
target_include_directories(look_primitives_harness PRIVATE include)
target_link_libraries(look_primitives_harness PRIVATE linkpoint_base_stub_obj)

# settings_panels_harness — mirror cycle 545:
# Android PR #383 split Notifications/Connection panels. Qt-free.
add_executable(settings_panels_harness
    tools/settings_panels_harness.cpp)
target_include_directories(settings_panels_harness PRIVATE include)
target_link_libraries(settings_panels_harness PRIVATE linkpoint_base_stub_obj)

# ice_restart_harness — mirror cycle 546:
# Android PR #371 ICE-restart + grid-aware reconnect. Qt-free.
add_executable(ice_restart_harness
    tools/ice_restart_harness.cpp)
target_include_directories(ice_restart_harness PRIVATE include)
target_link_libraries(ice_restart_harness PRIVATE linkpoint_base_stub_obj)

# inventory_multi_select_harness — mirror cycle 547:
# Android PR #356 inventory multi-select + bulk actions. Qt-free.
add_executable(inventory_multi_select_harness
    tools/inventory_multi_select_harness.cpp)
target_include_directories(inventory_multi_select_harness PRIVATE include)
target_link_libraries(inventory_multi_select_harness PRIVATE linkpoint_base_stub_obj)

# cockpit_split_harness — mirror cycle 548:
# Android PR #353 split cockpit routing/badges/voice/chrome. Qt-free.
add_executable(cockpit_split_harness
    tools/cockpit_split_harness.cpp)
target_include_directories(cockpit_split_harness PRIVATE include)
target_link_libraries(cockpit_split_harness PRIVATE linkpoint_base_stub_obj)

# sit_camera_transitions_harness — mirror cycle 549:
# Android PR #403 sit-camera transition clearing. Qt-free.
add_executable(sit_camera_transitions_harness
    tools/sit_camera_transitions_harness.cpp)
target_include_directories(sit_camera_transitions_harness PRIVATE include)
target_link_libraries(sit_camera_transitions_harness PRIVATE linkpoint_base_stub_obj)

# sculpt_prim_geometry_harness — mirror cycle 551:
# Android PR #545 sculpt seam/invert + linear taper/shear. Qt-free.
add_executable(sculpt_prim_geometry_harness
    tools/sculpt_prim_geometry_harness.cpp)
target_include_directories(sculpt_prim_geometry_harness PRIVATE include)
target_link_libraries(sculpt_prim_geometry_harness PRIVATE linkpoint_base_stub_obj)

# head_tracked_spatial_audio_harness — mirror cycle 552:
# Android PR #568 head-tracked spatial audio. Qt-free.
add_executable(head_tracked_spatial_audio_harness
    tools/head_tracked_spatial_audio_harness.cpp)
target_include_directories(head_tracked_spatial_audio_harness PRIVATE include)
target_link_libraries(head_tracked_spatial_audio_harness PRIVATE linkpoint_base_stub_obj)

# themed_guardrails_harness — mirror cycle 553:
# Android PR #574 themed/a11y guardrails. Qt-free.
add_executable(themed_guardrails_harness
    tools/themed_guardrails_harness.cpp)
target_include_directories(themed_guardrails_harness PRIVATE include)
target_link_libraries(themed_guardrails_harness PRIVATE linkpoint_base_stub_obj)

# lit_shader_contract_harness — mirror cycle 554:
# Android PR #546 lit-shader normal/emissive. Qt-free.
add_executable(lit_shader_contract_harness
    tools/lit_shader_contract_harness.cpp)
target_include_directories(lit_shader_contract_harness PRIVATE include)
target_link_libraries(lit_shader_contract_harness PRIVATE linkpoint_base_stub_obj)

# hold_pad_release_harness — mirror cycle 555:
# design D625 planet hold-pad total release. Qt-free.
add_executable(hold_pad_release_harness
    tools/hold_pad_release_harness.cpp)
target_include_directories(hold_pad_release_harness PRIVATE include)
target_link_libraries(hold_pad_release_harness PRIVATE linkpoint_base_stub_obj)

# spatial_audio_status_harness — mirror cycle 556:
# design D627 C.8 spatial-audio status. Qt-free.
add_executable(spatial_audio_status_harness
    tools/spatial_audio_status_harness.cpp)
target_include_directories(spatial_audio_status_harness PRIVATE include)
target_link_libraries(spatial_audio_status_harness PRIVATE linkpoint_base_stub_obj)

# render_pipeline_hygiene_harness — mirror cycle 558:
# Android PR #554 GLES pipeline hygiene. Qt-free.
add_executable(render_pipeline_hygiene_harness
    tools/render_pipeline_hygiene_harness.cpp)
target_include_directories(render_pipeline_hygiene_harness PRIVATE include)
target_link_libraries(render_pipeline_hygiene_harness PRIVATE linkpoint_base_stub_obj)

# binaural_hrtf_harness — mirror cycle 559:
# Android PR #542 binaural HRTF mixer. Qt-free.
add_executable(binaural_hrtf_harness
    tools/binaural_hrtf_harness.cpp)
target_include_directories(binaural_hrtf_harness PRIVATE include)
target_link_libraries(binaural_hrtf_harness PRIVATE linkpoint_base_stub_obj)

# gyro_camera_harness — mirror cycle 561:
# Android PR #487 handheld gyro camera. Qt-free.
add_executable(gyro_camera_harness
    tools/gyro_camera_harness.cpp)
target_include_directories(gyro_camera_harness PRIVATE include)
target_link_libraries(gyro_camera_harness PRIVATE linkpoint_base_stub_obj)

# inventory_give_consolidation_harness — mirror cycle 562:
# Android PR #508 inventory sheet/give consolidation. Qt-free.
add_executable(inventory_give_consolidation_harness
    tools/inventory_give_consolidation_harness.cpp)
target_include_directories(inventory_give_consolidation_harness PRIVATE include)
target_link_libraries(inventory_give_consolidation_harness PRIVATE linkpoint_base_stub_obj)

# map_reply_routing_harness — mirror cycle 563:
# Android PR #579 map-reply routing + diagnostic locale. Qt-free.
add_executable(map_reply_routing_harness
    tools/map_reply_routing_harness.cpp)
target_include_directories(map_reply_routing_harness PRIVATE include)
target_link_libraries(map_reply_routing_harness PRIVATE linkpoint_base_stub_obj)

# eep_settings_harness — mirror cycle 564:
# Android PR #538 EEP Settings fetcher/picker. Qt-free.
add_executable(eep_settings_harness
    tools/eep_settings_harness.cpp)
target_include_directories(eep_settings_harness PRIVATE include)
target_link_libraries(eep_settings_harness PRIVATE linkpoint_base_stub_obj)

# layered_test_strategy_harness — mirror cycle 565:
# Android PR #573 layered Robolectric/GMD tests. Qt-free.
add_executable(layered_test_strategy_harness
    tools/layered_test_strategy_harness.cpp)
target_include_directories(layered_test_strategy_harness PRIVATE include)
target_link_libraries(layered_test_strategy_harness PRIVATE linkpoint_base_stub_obj)

# wearable_udp_persistence_harness — mirror cycle 566:
# Android PR #537 wearable UDP persistence. Qt-free.
add_executable(wearable_udp_persistence_harness
    tools/wearable_udp_persistence_harness.cpp)
target_include_directories(wearable_udp_persistence_harness PRIVATE include)
target_link_libraries(wearable_udp_persistence_harness PRIVATE linkpoint_base_stub_obj)

# shared_state_parity_harness — mirror cycle 567:
# Android PR #540 shared state/SimStats/22-screen. Qt-free.
add_executable(shared_state_parity_harness
    tools/shared_state_parity_harness.cpp)
target_include_directories(shared_state_parity_harness PRIVATE include)
target_link_libraries(shared_state_parity_harness PRIVATE linkpoint_base_stub_obj)

# language_picker_harness — mirror cycle 568:
# Android PR #569 language pill/picker. Qt-free.
add_executable(language_picker_harness
    tools/language_picker_harness.cpp)
target_include_directories(language_picker_harness PRIVATE include)
target_link_libraries(language_picker_harness PRIVATE linkpoint_base_stub_obj)

# docked_viewport_harness — mirror cycle 569:
# Android PR #531 docked viewport. Qt-free.
add_executable(docked_viewport_harness
    tools/docked_viewport_harness.cpp)
target_include_directories(docked_viewport_harness PRIVATE include)
target_link_libraries(docked_viewport_harness PRIVATE linkpoint_base_stub_obj)

# pbr_unify_harness — mirror cycle 570:
# Android PR #527 PBR unify. Qt-free.
add_executable(pbr_unify_harness
    tools/pbr_unify_harness.cpp)
target_include_directories(pbr_unify_harness PRIVATE include)
target_link_libraries(pbr_unify_harness PRIVATE linkpoint_base_stub_obj)

# async_state_harness — mirror cycle 571:
# Android PR #523 shared async state. Qt-free.
add_executable(async_state_harness
    tools/async_state_harness.cpp)
target_include_directories(async_state_harness PRIVATE include)
target_link_libraries(async_state_harness PRIVATE linkpoint_base_stub_obj)

# localized_context_harness — mirror cycle 572:
# Android PR #572 localized context + AO docked. Qt-free.
add_executable(localized_context_harness
    tools/localized_context_harness.cpp)
target_include_directories(localized_context_harness PRIVATE include)
target_link_libraries(localized_context_harness PRIVATE linkpoint_base_stub_obj)

# xr_spatial_localization_harness — mirror cycle 574:
# Apple 1eaece17 XR spatial localisation. Qt-free.
add_executable(xr_spatial_localization_harness
    tools/xr_spatial_localization_harness.cpp)
target_include_directories(xr_spatial_localization_harness PRIVATE include)
target_link_libraries(xr_spatial_localization_harness PRIVATE linkpoint_base_stub_obj)

# runtime_layer_fixes_harness — mirror cycle 575:
# Apple 8983e4a3 runtime layer. Qt-free.
add_executable(runtime_layer_fixes_harness
    tools/runtime_layer_fixes_harness.cpp)
target_include_directories(runtime_layer_fixes_harness PRIVATE include)
target_link_libraries(runtime_layer_fixes_harness PRIVATE linkpoint_base_stub_obj)

# terrain_projector_uniforms_harness — mirror cycle 576:
# Android PR #582 terrain projector uniforms. Qt-free.
add_executable(terrain_projector_uniforms_harness
    tools/terrain_projector_uniforms_harness.cpp)
target_include_directories(terrain_projector_uniforms_harness PRIVATE include)
target_link_libraries(terrain_projector_uniforms_harness PRIVATE linkpoint_base_stub_obj)

# shared_state_remainder_harness — mirror cycle 577:
# Android PR #540 remainder convergence. Qt-free.
add_executable(shared_state_remainder_harness
    tools/shared_state_remainder_harness.cpp)
target_include_directories(shared_state_remainder_harness PRIVATE include)
target_link_libraries(shared_state_remainder_harness PRIVATE linkpoint_base_stub_obj)

# simstats_freshness_harness — mirror cycle 578:
# D645/C.17 SimStats freshness + stale state block. Qt-free.
add_executable(simstats_freshness_harness
    tools/simstats_freshness_harness.cpp)
target_include_directories(simstats_freshness_harness PRIVATE include)
target_link_libraries(simstats_freshness_harness PRIVATE linkpoint_base_stub_obj)

# cof_trash_guards_harness — mirror cycle 579:
# Android PR #609 Current Outfit / Trash guards. Qt-free.
add_executable(cof_trash_guards_harness
    tools/cof_trash_guards_harness.cpp)
target_include_directories(cof_trash_guards_harness PRIVATE include)
target_link_libraries(cof_trash_guards_harness PRIVATE linkpoint_base_stub_obj)

# terrain_snap_harness — mirror cycle 580:
# Android PR #588 grounded terrain snap. Qt-free.
add_executable(terrain_snap_harness
    tools/terrain_snap_harness.cpp)
target_include_directories(terrain_snap_harness PRIVATE include)
target_link_libraries(terrain_snap_harness PRIVATE linkpoint_base_stub_obj)

# progress_track_tokens_harness — mirror cycle 581:
# Android PR #640 progress track tokens. Qt-free.
add_executable(progress_track_tokens_harness
    tools/progress_track_tokens_harness.cpp)
target_include_directories(progress_track_tokens_harness PRIVATE include)
target_link_libraries(progress_track_tokens_harness PRIVATE linkpoint_base_stub_obj)

# modal_overlay_gating_harness — mirror cycle 582:
# Android PR #645 modal-only overlay gating. Qt-free.
add_executable(modal_overlay_gating_harness
    tools/modal_overlay_gating_harness.cpp)
target_include_directories(modal_overlay_gating_harness PRIVATE include)
target_link_libraries(modal_overlay_gating_harness PRIVATE linkpoint_base_stub_obj)

# hud_overlay_layout_harness — mirror cycle 583:
# Android 764e98e0 HUD overlay layout/padding. Qt-free.
add_executable(hud_overlay_layout_harness
    tools/hud_overlay_layout_harness.cpp)
target_include_directories(hud_overlay_layout_harness PRIVATE include)
target_link_libraries(hud_overlay_layout_harness PRIVATE linkpoint_base_stub_obj)

# multi_grid_cache_quota_harness — mirror cycle 584:
# Android PR #677 global multi-grid cache quota. Qt-free.
add_executable(multi_grid_cache_quota_harness
    tools/multi_grid_cache_quota_harness.cpp)
target_include_directories(multi_grid_cache_quota_harness PRIVATE include)
target_link_libraries(multi_grid_cache_quota_harness PRIVATE linkpoint_base_stub_obj)

# bounded_session_caches_harness — mirror cycle 585:
# Android PR #676 bounded animation/session/texture-hint caches. Qt-free.
add_executable(bounded_session_caches_harness
    tools/bounded_session_caches_harness.cpp)
target_include_directories(bounded_session_caches_harness PRIVATE include)
target_link_libraries(bounded_session_caches_harness PRIVATE linkpoint_base_stub_obj)

# locale_pack_parity_harness — mirror cycle 586:
# Android PR #649 locale packs/BCP-47/parity gate. Qt-free.
add_executable(locale_pack_parity_harness
    tools/locale_pack_parity_harness.cpp)
target_include_directories(locale_pack_parity_harness PRIVATE include)
target_link_libraries(locale_pack_parity_harness PRIVATE linkpoint_base_stub_obj)

# buy_linden_shortfall_harness — mirror cycle 587:
# Android PR #697 Buy L$ shortfall actions. Qt-free.
add_executable(buy_linden_shortfall_harness
    tools/buy_linden_shortfall_harness.cpp)
target_include_directories(buy_linden_shortfall_harness PRIVATE include)
target_link_libraries(buy_linden_shortfall_harness PRIVATE linkpoint_base_stub_obj)

# test_transport_boundary_harness — mirror cycle 588:
# Android PR #756 test-only transport relocation. Qt-free.
add_executable(test_transport_boundary_harness
    tools/test_transport_boundary_harness.cpp)
target_include_directories(test_transport_boundary_harness PRIVATE include)
target_link_libraries(test_transport_boundary_harness PRIVATE linkpoint_base_stub_obj)

# instanced_batch_bounds_harness — mirror cycle 589:
# Android PR #694 instanced bounds/kinematics. Qt-free.
add_executable(instanced_batch_bounds_harness
    tools/instanced_batch_bounds_harness.cpp)
target_include_directories(instanced_batch_bounds_harness PRIVATE include)
target_link_libraries(instanced_batch_bounds_harness PRIVATE linkpoint_base_stub_obj)

# script_wire_ids_harness — mirror cycle 590:
# Android PR #800 ScriptAnswerYes 132 / ScriptControlChange 189. Qt-free.
add_executable(script_wire_ids_harness
    tools/script_wire_ids_harness.cpp)
target_include_directories(script_wire_ids_harness PRIVATE include)
target_link_libraries(script_wire_ids_harness PRIVATE linkpoint_base_stub_obj)

# rlva_run_sit_locks_harness — mirror cycle 591:
# Android PR #796 RLVa @alwaysrun/@temprun/@sitground/@sittp. Qt-free.
add_executable(rlva_run_sit_locks_harness
    tools/rlva_run_sit_locks_harness.cpp)
target_include_directories(rlva_run_sit_locks_harness PRIVATE include)
target_link_libraries(rlva_run_sit_locks_harness PRIVATE linkpoint_base_stub_obj)

# surface_info_harness — mirror cycle 592:
# Android PR #815 SurfaceInfo wire order/UV-ST/normals. Qt-free.
add_executable(surface_info_harness
    tools/surface_info_harness.cpp)
target_include_directories(surface_info_harness PRIVATE include)
target_link_libraries(surface_info_harness PRIVATE linkpoint_base_stub_obj)

# notecard_embedded_items_harness — mirror cycle 593:
# Android PR #806 LLEmbeddedItems preservation. Qt-free.
add_executable(notecard_embedded_items_harness
    tools/notecard_embedded_items_harness.cpp)
target_include_directories(notecard_embedded_items_harness PRIVATE include)
target_link_libraries(notecard_embedded_items_harness PRIVATE linkpoint_base_stub_obj)

# scaled_scene_target_harness — mirror cycle 594:
# Android PR #662 GLES scaled-scene FBO. Qt-free.
add_executable(scaled_scene_target_harness
    tools/scaled_scene_target_harness.cpp)
target_include_directories(scaled_scene_target_harness PRIVATE include)
target_link_libraries(scaled_scene_target_harness PRIVATE linkpoint_base_stub_obj)

# unified_hud_harness — mirror cycle 595:
# Android PR #842 unified HUD. Qt-free.
add_executable(unified_hud_harness
    tools/unified_hud_harness.cpp)
target_include_directories(unified_hud_harness PRIVATE include)
target_link_libraries(unified_hud_harness PRIVATE linkpoint_base_stub_obj)

# grid_webview_storage_harness — mirror cycle 596:
# Android PR #848 per-grid WebView storage. Qt-free.
add_executable(grid_webview_storage_harness
    tools/grid_webview_storage_harness.cpp)
target_include_directories(grid_webview_storage_harness PRIVATE include)
target_link_libraries(grid_webview_storage_harness PRIVATE linkpoint_base_stub_obj)

# planet_render_budgets_harness — mirror cycle 597:
# Android PR #798 PlanetRenderer budgets. Qt-free.
add_executable(planet_render_budgets_harness
    tools/planet_render_budgets_harness.cpp)
target_include_directories(planet_render_budgets_harness PRIVATE include)
target_link_libraries(planet_render_budgets_harness PRIVATE linkpoint_base_stub_obj)

# effects_budgets_harness — mirror cycle 598:
# Android PR #765 unified light/particle/weather budgets. Qt-free.
add_executable(effects_budgets_harness
    tools/effects_budgets_harness.cpp)
target_include_directories(effects_budgets_harness PRIVATE include)
target_link_libraries(effects_budgets_harness PRIVATE linkpoint_base_stub_obj)

# canonical_string_catalogs_harness — mirror cycle 599:
# Android PR #773 canonical string-catalog ordering. Qt-free.
add_executable(canonical_string_catalogs_harness
    tools/canonical_string_catalogs_harness.cpp)
target_include_directories(canonical_string_catalogs_harness PRIVATE include)
target_link_libraries(canonical_string_catalogs_harness PRIVATE linkpoint_base_stub_obj)

# publish_verify_fixes_harness — mirror cycle 600:
# Android eddd26e6 Publish-verify fixes. Qt-free.
add_executable(publish_verify_fixes_harness
    tools/publish_verify_fixes_harness.cpp)
target_include_directories(publish_verify_fixes_harness PRIVATE include)
target_link_libraries(publish_verify_fixes_harness PRIVATE linkpoint_base_stub_obj)

# offline_presence_order_harness — mirror cycle 601:
# Android bb0fb41b Busy-after-connect. Qt-free.
add_executable(offline_presence_order_harness
    tools/offline_presence_order_harness.cpp)
target_include_directories(offline_presence_order_harness PRIVATE include)
target_link_libraries(offline_presence_order_harness PRIVATE linkpoint_base_stub_obj)

# platform_floor_harness — mirror cycle 602:
# Android minSdk 29 floor. Qt-free.
add_executable(platform_floor_harness
    tools/platform_floor_harness.cpp)
target_include_directories(platform_floor_harness PRIVATE include)
target_link_libraries(platform_floor_harness PRIVATE linkpoint_base_stub_obj)

# viewport_host_harness — mirror cycle 604:
# Apple PR #208 viewport host. Qt-free.
add_executable(viewport_host_harness
    tools/viewport_host_harness.cpp)
target_include_directories(viewport_host_harness PRIVATE include)
target_link_libraries(viewport_host_harness PRIVATE linkpoint_base_stub_obj)

# multiplatform_build_config_harness — mirror cycle 605:
# Apple PR #211 multiplatform build config. Qt-free.
add_executable(multiplatform_build_config_harness
    tools/multiplatform_build_config_harness.cpp)
target_include_directories(multiplatform_build_config_harness PRIVATE include)
target_link_libraries(multiplatform_build_config_harness PRIVATE linkpoint_base_stub_obj)

# focus_wrappers_harness — mirror cycle 606:
# Apple PR #195 shared focus wrappers. Qt-free.
add_executable(focus_wrappers_harness
    tools/focus_wrappers_harness.cpp)
target_include_directories(focus_wrappers_harness PRIVATE include)
target_link_libraries(focus_wrappers_harness PRIVATE linkpoint_base_stub_obj)

# world_tools_harness — mirror cycle 607:
# Apple PR #167 capability-gated world tools. Qt-free.
add_executable(world_tools_harness
    tools/world_tools_harness.cpp)
target_include_directories(world_tools_harness PRIVATE include)
target_link_libraries(world_tools_harness PRIVATE linkpoint_base_stub_obj)

# daily_driver_localization_ratchet_harness — mirror cycle 608:
# Apple PR #187 daily-driver localization ratchet. Qt-free.
add_executable(daily_driver_localization_ratchet_harness
    tools/daily_driver_localization_ratchet_harness.cpp)
target_include_directories(daily_driver_localization_ratchet_harness PRIVATE include)
target_link_libraries(daily_driver_localization_ratchet_harness PRIVATE linkpoint_base_stub_obj)

# teleport_failure_policy_harness — mirror cycle 612:
# Android PR #851 teleport invalid_tport policy. Qt-free.
add_executable(teleport_failure_policy_harness
    tools/teleport_failure_policy_harness.cpp)
target_include_directories(teleport_failure_policy_harness PRIVATE include)
target_link_libraries(teleport_failure_policy_harness PRIVATE linkpoint_base_stub_obj)

# social_profile_contacts_harness — mirror cycle 613:
# Apple PR #207 social/profile/contacts. Qt-free.
add_executable(social_profile_contacts_harness
    tools/social_profile_contacts_harness.cpp)
target_include_directories(social_profile_contacts_harness PRIVATE include)
target_link_libraries(social_profile_contacts_harness PRIVATE linkpoint_base_stub_obj)

# viewport_staged_migration_harness — mirror cycle 614:
# Apple PR #216 staged viewport consolidation. Qt-free.
add_executable(viewport_staged_migration_harness
    tools/viewport_staged_migration_harness.cpp)
target_include_directories(viewport_staged_migration_harness PRIVATE include)
target_link_libraries(viewport_staged_migration_harness PRIVATE linkpoint_base_stub_obj)

# observable_migration_harness — mirror cycle 615:
# Apple PR #192 @Observable migration. Qt-free.
add_executable(observable_migration_harness
    tools/observable_migration_harness.cpp)
target_include_directories(observable_migration_harness PRIVATE include)
target_link_libraries(observable_migration_harness PRIVATE linkpoint_base_stub_obj)

# filament_handle_lifecycle_harness — mirror cycle 628:
# Android PR #549 Filament handle lifecycles + FOV resize. Qt-free.
add_executable(filament_handle_lifecycle_harness
    tools/filament_handle_lifecycle_harness.cpp)
target_include_directories(filament_handle_lifecycle_harness PRIVATE include)
target_link_libraries(filament_handle_lifecycle_harness PRIVATE linkpoint_base_stub_obj)

# Full-suite ctest registration (cycle 637, D-C637-1/2):
# every *_harness target is a test, run from the source
# root (file-reading harnesses resolve repo paths
# relative to it). CI runs ctest --output-on-failure on
# both matrix legs; no exclusion, no swallowed failure.
enable_testing()
get_property(_lp_targets DIRECTORY
    PROPERTY BUILDSYSTEM_TARGETS)
foreach(_lp_target IN LISTS _lp_targets)
    if(_lp_target MATCHES "_harness$")
        add_test(NAME ${_lp_target}
            COMMAND ${_lp_target}
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    endif()
endforeach()
