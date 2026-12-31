# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

cmake_minimum_required(VERSION 3.16)
project(TACDev VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Disable Qt auto-tools — this library has no Qt dependency.
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# No Qt — this is a pure qtac-core DLL.
add_library(TACDev SHARED
    TACDev.h
    TACDev.cpp
    TACDevCore.h
    TACDevCore.cpp
)

target_include_directories(TACDev PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../library/include
)

if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(_TACDEV_WINTARGET "Win32")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64" OR CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64")
        set(_TACDEV_WINTARGET "ARM64")
    else()
        set(_TACDEV_WINTARGET "x64")
    endif()
    target_link_directories(TACDev PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../__Builds/${_TACDEV_WINTARGET}/Release/lib"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../__Builds/${_TACDEV_WINTARGET}/Debug/lib"
    )
endif()

target_link_libraries(TACDev PRIVATE
    qtac-core
    serialport
)

if(WIN32 OR APPLE)
    if(COMMAND link_ftd2xx)
        link_ftd2xx(TACDev)
    endif()
endif()

if(WIN32)
    target_link_libraries(TACDev PRIVATE
        Advapi32
        SetupAPI
        cfgmgr32
    )
elseif(APPLE)
    set_target_properties(TACDev PROPERTIES
        INSTALL_RPATH "@loader_path"
    )
endif()

target_compile_definitions(TACDev PRIVATE
    TACDEV_LIBRARY
    $<$<CONFIG:Debug>:DEBUG;_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG;_NDEBUG>
)

install(TARGETS TACDev
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
