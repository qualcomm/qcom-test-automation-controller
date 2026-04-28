# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.24)
project(QTAC-Workspace VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

option(BUILD_UI "Build GUI applications and UI libraries" ON)

if(BUILD_UI)
    find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core Multimedia)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Gui Multimedia MultimediaWidgets Network SerialPort Widgets Xml)
else()
    find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Core Network SerialPort Xml)
endif()

qt_standard_project_setup(REQUIRES 6.8)
include(GNUInstallDirs)

add_subdirectory(third-party)
add_subdirectory(src/libraries)
if(BUILD_UI)
    add_subdirectory(src/applications)
endif()
add_subdirectory(interfaces)

install(DIRECTORY configurations/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtac/configurations
)
