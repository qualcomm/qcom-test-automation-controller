# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear
#
# Standalone CMake project for the `taccl` CLI.
# This project deliberately does NOT depend on Qt or the rest of the
# qtac-cli build. It only links against the TACDev shared library.

# Guard standalone-only preamble so this file can also be used via
# add_subdirectory() from a parent build (e.g. source/CMakeLists.txt).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(taccl LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# taccl has no Qt sources — disable auto-tools so a Qt parent build does
# not run MOC/UIC/RCC over our source files unnecessarily.
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

# Prefer the matching TACDev API from this non-gui tree. Fall back to the
# shared interface headers when this CLI is built outside the repository.
set(_TACDEV_DEFAULT_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../tacdev")
if(NOT EXISTS "${_TACDEV_DEFAULT_INCLUDE_DIR}/TACDev.h")
    set(_TACDEV_DEFAULT_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../interfaces/C++/TACDev")
endif()
set(TACDEV_INCLUDE_DIR
    "${_TACDEV_DEFAULT_INCLUDE_DIR}"
    CACHE PATH "Directory containing TACDev.h")
unset(_TACDEV_DEFAULT_INCLUDE_DIR)

# Where to find TACDev.lib (import library on Windows) or libTACDev.so (Linux).
# On Windows the import lib (TACDev.lib / TACDevd.lib) is typically produced
# next to the DLL under the main qtac-cli build output.
set(TACDEV_LIBRARY_DIR
    ""
    CACHE PATH "Directory containing TACDev import library (TACDev.lib / libTACDev.so)")

set(TACDEV_LIBRARY_NAME
    "TACDev"
    CACHE STRING "Name of the TACDev library to link against (TACDev or TACDevd)")

# ---------------------------------------------------------------------------
# Third-party (header-only) dependencies via FetchContent
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG        v2.4.2
)
FetchContent_MakeAvailable(cli11)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(taccl
    main.cpp
    Device.cpp
    Device.h
    Output.cpp
    Output.h
    BootSequences.cpp
    BootSequences.h
    Commands.cpp
    Commands.h
    DeviceList.cpp
    DeviceList.h
    QuickCommands.cpp
    QuickCommands.h
    ScriptVars.cpp
    ScriptVars.h
    StateControls.cpp
    StateControls.h
    Utility.cpp
    Utility.h
    Errors.h
)

target_include_directories(taccl PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${TACDEV_INCLUDE_DIR}
)

if(TACDEV_LIBRARY_DIR)
    target_link_directories(taccl PRIVATE ${TACDEV_LIBRARY_DIR})
endif()

target_link_libraries(taccl PRIVATE
    CLI11::CLI11
    qtac-core
    ${TACDEV_LIBRARY_NAME}
)

if(WIN32)
    # TACDev headers assume DLL import on the client side (default when
    # TACDEV_LIBRARY is not defined) - nothing extra needed here.
endif()

install(TARGETS taccl RUNTIME DESTINATION bin)