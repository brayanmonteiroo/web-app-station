# SPDX-License-Identifier: MIT
add_subdirectory(core)

add_library(webappstation-app STATIC
    AppController.cpp
    AppController.h
)

target_link_libraries(webappstation-app
    PUBLIC
        webappstation-core
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Widgets
)

target_compile_definitions(webappstation-app
    PUBLIC
        WEBAPPSTATION_VERSION="${PROJECT_VERSION}"
)

target_include_directories(webappstation-app
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/core
)

qt_add_executable(webappstation
    main.cpp
)

qt_add_qml_module(webappstation
    URI WebAppStation
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        qml/Main.qml
        qml/AppMenuTitle.qml
        qml/ParamUtils.js
        qml/pages/WebAppListPage.qml
        qml/pages/WebAppEditorPage.qml
        qml/pages/FaviconPage.qml
        qml/pages/AboutPage.qml
        qml/pages/ShortcutsPage.qml
)

# Ícone no binário: Wayland/Plasma cai no ícone genérico se o tema não
# tiver org.kde.webappstation (comum ao rodar do build/ ou AppImage).
set(_app_icon_png "${CMAKE_SOURCE_DIR}/resources/icons/org.kde.webappstation.png")
set_source_files_properties("${_app_icon_png}" PROPERTIES
    QT_RESOURCE_ALIAS "org.kde.webappstation.png"
)
set(_ui_icon_names
    menu update add edit delete open ok cancel back shortcuts about exit
)
set(_ui_icon_files)
foreach(_name IN LISTS _ui_icon_names)
    set(_svg "${CMAKE_SOURCE_DIR}/resources/icons/ui/${_name}.svg")
    set_source_files_properties("${_svg}" PROPERTIES
        QT_RESOURCE_ALIAS "ui/${_name}.svg"
    )
    list(APPEND _ui_icon_files "${_svg}")
endforeach()
qt_add_resources(webappstation "app_icons"
    PREFIX "/icons"
    FILES
        "${_app_icon_png}"
        ${_ui_icon_files}
)

target_link_libraries(webappstation
    PRIVATE
        webappstation-app
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
        Qt6::Concurrent
        Qt6::Widgets
)

target_compile_definitions(webappstation
    PRIVATE
        WEBAPPSTATION_VERSION="${PROJECT_VERSION}"
)

install(TARGETS webappstation RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
