# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.22)

project(webappstation VERSION 1.1.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(BUILD_TESTING "Build automated tests" ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    DBus
    Qml
    Quick
    QuickControls2
    Network
    Concurrent
    Widgets
    LinguistTools
)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)
endif()

add_subdirectory(src)

install(PROGRAMS org.kde.webappstation.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES resources/icons/org.kde.webappstation.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES resources/icons/org.kde.webappstation.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
install(DIRECTORY resources/firefox
        DESTINATION ${CMAKE_INSTALL_DATADIR}/webappstation)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(autotests)
endif()
