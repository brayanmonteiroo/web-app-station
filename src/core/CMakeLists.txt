# SPDX-License-Identifier: MIT

set(_ts_file "${CMAKE_SOURCE_DIR}/translations/webappstation_en.ts")
set(_qm_file "${CMAKE_CURRENT_BINARY_DIR}/webappstation_en.qm")

add_custom_command(
    OUTPUT "${_qm_file}"
    COMMAND Qt6::lrelease "${_ts_file}" -qm "${_qm_file}"
    DEPENDS "${_ts_file}"
    COMMENT "Compilando tradução Qt (webappstation_en.qm)"
    VERBATIM
)

add_library(webappstation-core STATIC
    Browser.cpp
    Browser.h
    BrowserDetector.cpp
    BrowserDetector.h
    DesktopEntry.cpp
    DesktopEntry.h
    ExecBuilder.cpp
    ExecBuilder.h
    FaviconService.cpp
    FaviconService.h
    LocaleService.cpp
    LocaleService.h
    Paths.h
    ProfileService.cpp
    ProfileService.h
    ThemeService.cpp
    ThemeService.h
    UiConfig.cpp
    UiConfig.h
    UpdateService.cpp
    UpdateService.h
    WebApp.cpp
    WebApp.h
    WebAppManager.cpp
    WebAppManager.h
)

qt_add_resources(webappstation-core "app_i18n"
    PREFIX "/i18n"
    BASE "${CMAKE_CURRENT_BINARY_DIR}"
    FILES "${_qm_file}"
)

target_include_directories(webappstation-core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(webappstation-core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::DBus
        Qt6::Network
        Qt6::Concurrent
)
