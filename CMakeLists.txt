cmake_minimum_required(VERSION 3.28)
# C is REQUIRED: the wayland protocol .c files (scanner private-code) compile
# with the C compiler — with CXX-only they are silently skipped and every
# *_interface symbol is undefined at link (verified across many CI runs).
project(BytwXDesktop VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick QuickControls2 QuickEffects DBus WaylandClient Gui Test LinguistTools)

qt_standard_project_setup()

# ---------------------------------------------------------------------------
# i18n: lupdate/lrelease integration (source language = English, targets = vi_VN + others)
# ---------------------------------------------------------------------------
set(BYTWX_I18N_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(BYTWX_I18N_TS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/i18n")
set(BYTWX_I18N_LANGS "vi_VN")  # Add more: de_DE fr_FR zh_CN ...

# Collect all QML + C++ sources for lupdate
file(GLOB_RECURSE BYTWX_QML_SOURCES
    "${BYTWX_I18N_SOURCE_DIR}/shell/*.qml"
)
file(GLOB_RECURSE BYTWX_CPP_SOURCES
    "${BYTWX_I18N_SOURCE_DIR}/shell/*.cpp"
    "${BYTWX_I18N_SOURCE_DIR}/shell/*.h"
    "${BYTWX_I18N_SOURCE_DIR}/wayland/*.cpp"
    "${BYTWX_I18N_SOURCE_DIR}/wayland/*.h"
)

# lupdate/lrelease: Qt6LinguistTools provides them; find_program covers minimal installs.
# CI installs qt6-tools-dev-tools (binaries live in /usr/lib/qt6/bin, on PATH via GITHUB_PATH).
find_program(QT6_LUPDATE_BIN lupdate HINTS /usr/lib/qt6/bin)
find_program(QT6_LRELEASE_BIN lrelease HINTS /usr/lib/qt6/bin)
set(BYTWX_LUPDATE "${Qt6_LUPDATE_EXECUTABLE}")
if(NOT BYTWX_LUPDATE)
    set(BYTWX_LUPDATE "${QT6_LUPDATE_BIN}")
endif()
set(BYTWX_LRELEASE "${Qt6_LRELEASE_EXECUTABLE}")
if(NOT BYTWX_LRELEASE)
    set(BYTWX_LRELEASE "${QT6_LRELEASE_BIN}")
endif()

# lupdate target
add_custom_target(bytwx-i18n-update
    COMMAND ${BYTWX_LUPDATE}
        ${BYTWX_QML_SOURCES} ${BYTWX_CPP_SOURCES}
        -ts ${BYTWX_I18N_TS_DIR}/bytwx_${BYTWX_I18N_LANGS}.ts
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Updating translation files (lupdate)"
)

# lrelease target
add_custom_target(bytwx-i18n-release
    COMMAND ${BYTWX_LRELEASE}
        ${BYTWX_I18N_TS_DIR}/bytwx_${BYTWX_I18N_LANGS}.ts
        -qm ${CMAKE_CURRENT_BINARY_DIR}/i18n/bytwx_${BYTWX_I18N_LANGS}.qm
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Releasing translation files (lrelease)"
)

# Install .qm files
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/i18n/bytwx_${BYTWX_I18N_LANGS}.qm
    DESTINATION ${CMAKE_INSTALL_DATADIR}/bytwx/i18n
    COMPONENT translations
)

# ---------------------------------------------------------------------------
# BytwX-Design-System — consumed as a tagged release (ARCHITECTURE.md §4.3).
# Pinned via the git submodule in external/ (checkout at tag v0.0.2).
# ---------------------------------------------------------------------------
add_subdirectory(external/BytwX-Design-System)

# ---------------------------------------------------------------------------
# bytwx-shell — Phase-3 M3.1 runtime skeleton.
# ---------------------------------------------------------------------------
qt_add_executable(bytwx-shell
    src/shell/main.cpp
    src/shell/bxsettingsclient.cpp
    src/shell/bxappindex.cpp
    src/shell/bxthemeiconprovider.cpp
    src/shell/bxquicksettings.cpp
    src/shell/bxnotifications.cpp
    src/shell/bxtray.cpp
    src/shell/bxdesktopicons.cpp
    src/shell/bxsearch.cpp
    src/shell/bxcalendar.cpp
    src/shell/bxshellservice.cpp
    src/shell/bxlogindclient.cpp
    src/shell/bxkeyboardshortcuts.cpp
    src/shell/bxaccessibility.cpp
    src/shell/bxsortfilterproxy.h # AUTOMOC: QML-usable filter proxy (replaces missing third-party type)
    src/shell/bxpamauth.h # AUTOMOC: PAM-backed lock-screen authentication (L7)
    src/shell/bxpamauth.cpp
    src/shell/bxclipboard.cpp
    src/wayland/bxtoplevels.cpp
    src/wayland/bxseat.cpp
    src/wayland/bxlayershell.cpp
)

# wlr-foreign-toplevel-management client code (M4-Labwc milestone).
# Absolute source paths: the scanner macro keeps FILES literal in build
# commands (cwd = CMAKE_BINARY_DIR) — relative paths break out-of-tree
# configure (verified in compositor prototype CI).
# PRIVATE_CODE: the default public-code generator is deprecated (QTP0006);
# its interface symbols came up undefined at link on CI (missing
# wayland-*-protocol.c for foreign-toplevel — verified). private-code is
# the recommended generator for non-Qt-module targets.
qt_generate_wayland_protocol_client_sources(bytwx-shell
    PRIVATE_CODE
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wayland/wlr-foreign-toplevel-management-unstable-v1.xml
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wayland/wlr-layer-shell-unstable-v1.xml
        # xdg-shell: the layer-shell type table references xdg_popup/xdg_surface
        # interfaces — without compiling xdg-shell's protocol code they are
        # undefined at link (verified in CI).
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wayland/xdg-shell.xml
)

qt_add_qml_module(bytwx-shell
    URI BytwX.Shell
    VERSION 1.0
    QML_FILES
        src/shell/Shell.qml
        src/shell/QuickSettingsPanel.qml
        src/shell/NotificationPanel.qml
        src/shell/OverviewPanel.qml
        src/shell/HomeCenter.qml
        src/shell/SmartCapsule.qml
        src/shell/LockScreen.qml
    RESOURCES
        assets/wallpaper.png
        assets/logo.png
)

target_link_libraries(bytwx-shell PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::DBus
    Qt6::QuickEffects
    Qt6::WaylandClient
    bytwx-coreplugin
    bytwx-primitivesplugin
    bytwx-controlsplugin
    bytwx-fonts
)

# ---------------------------------------------------------------------------
# PAM lock-screen authentication (L7). Fail closed: when PAM is unavailable
# the shell builds without it and the lock UI exposes NO unlock path
# (bxpamauth.h available() == false).
# ---------------------------------------------------------------------------
option(BYTWX_ENABLE_PAM "Build PAM-backed lock-screen authentication" ON)
set(BYTWX_PAM_SERVICE "common-auth" CACHE STRING
    "PAM service stack used for lock-screen authentication")
if(BYTWX_ENABLE_PAM)
    find_path(PAM_INCLUDE_DIR NAMES security/pam_appl.h)
    find_library(PAM_LIBRARY NAMES pam)
    if(PAM_INCLUDE_DIR AND PAM_LIBRARY)
        target_compile_definitions(bytwx-shell PRIVATE
            BYTWX_HAVE_PAM=1
            BYTWX_PAM_SERVICE="${BYTWX_PAM_SERVICE}"
        )
        target_include_directories(bytwx-shell PRIVATE ${PAM_INCLUDE_DIR})
        target_link_libraries(bytwx-shell PRIVATE ${PAM_LIBRARY})
        message(STATUS "BytwX lock-screen authentication: PAM (${PAM_LIBRARY}, service ${BYTWX_PAM_SERVICE})")
    else()
        message(STATUS "Bytwx lock-screen authentication: PAM NOT found — build fails closed (no unlock path)")
    endif()
endif()

target_include_directories(bytwx-shell PRIVATE src/shell src/wayland ${CMAKE_CURRENT_BINARY_DIR})

# Layer-shell private-API attach (QPlatformNativeInterface). Needs Qt6::GuiPrivate
# (Ubuntu: qt6-base-private-dev). Default ON — the shell docks panels/backgrounds
# via wlr-layer-shell instead of floating xdg_toplevels. When private headers are
# missing the build auto-degrades to xdg_toplevel (fail-closed, documented state)
# instead of failing configure.
option(BYTWX_ENABLE_LAYERSHELL "Build layer-shell private-API attach" ON)
if(BYTWX_ENABLE_LAYERSHELL AND NOT TARGET Qt6::GuiPrivate)
    message(STATUS "Qt6::GuiPrivate not available — layer-shell attach disabled; shell runs as xdg_toplevel (degraded)")
    set(BYTWX_ENABLE_LAYERSHELL OFF)
endif()
if(BYTWX_ENABLE_LAYERSHELL)
    target_compile_definitions(bytwx-shell PRIVATE BYTWX_HAVE_QTGUI_PRIVATE=1)
    target_link_libraries(bytwx-shell PRIVATE Qt6::GuiPrivate)
endif()

# ---------------------------------------------------------------------------
# Unit tests (M7.1): toplevel state logic — runnable without a compositor.
# ---------------------------------------------------------------------------
option(BYTWX_BUILD_TESTS "Build unit tests" ON)
if(BYTWX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(src/wayland/tests)
    add_subdirectory(src/shell/tests)
endif()
set(BYTWX_QML_IMPORT_DIR "${CMAKE_BINARY_DIR}")
