# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear
#
# Entry point for the Qt-free non-gui/ subtree.
# Build from repo root:
#
#   cmake -S non-gui -B build/non-gui
#   cmake --build build/non-gui
#
# No Qt dependency required.

cmake_minimum_required(VERSION 3.22)
project(QTAC-NoGui VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# ---------------------------------------------------------------------------
# FTDI D2XX bootstrap — mirrors third-party/CMakeLists.txt logic so the
# source/ subtree can be built standalone without the root project.
# ---------------------------------------------------------------------------
if(WIN32)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64" OR CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64")
        set(FTDI_URL "https://web.archive.org/web/20250821211500/https://ftdichip.com/wp-content/uploads/2025/03/CDM-v2.12.36.20-for-ARM64-WHQL-Certified.zip")
        set(FTDI_ARCHIVE "CDM-v2.12.36.20-for-ARM64-WHQL-Certified.zip")
        set(FTDI_WIN_ARCH "ARM64")
        set(FTDI_ZIP_LIB_GLOB "ARM64/Release/FTD2XXstatic.lib")
        set(FTDI_ZIP_DLL_GLOB "ARM64/Release/FTD2XX.dll")
    else()
        set(FTDI_URL "https://web.archive.org/web/20250820134143/https://ftdichip.com/wp-content/uploads/2023/09/CDM-v2.12.36.4-WHQL-Certified.zip")
        set(FTDI_ARCHIVE "CDM-v2.12.36.4-WHQL-Certified.zip")
        set(FTDI_WIN_ARCH "x64")
        set(FTDI_ZIP_LIB_GLOB "amd64/ftd2xx.lib")
        set(FTDI_ZIP_DLL_GLOB "amd64/FTD2XX64.dll")
    endif()
    set(DEBUG_LIB   "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/lib/ftd2xx.lib")
    set(RELEASE_LIB "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/lib/ftd2xx.lib")
elseif(APPLE)
    set(FTDI_URL "https://web.archive.org/web/20260320163541/https://ftdichip.com/wp-content/uploads/2024/04/D2XX1.4.30.dmg")
    set(FTDI_ARCHIVE "D2XX1.4.30.dmg")
    if(NOT FTD2XX_LIBRARY AND DEFINED ENV{FTD2XX_LIBRARY})
        set(FTD2XX_LIBRARY "$ENV{FTD2XX_LIBRARY}")
    endif()

    set(FTDI_TARGET_ARCHS "${CMAKE_OSX_ARCHITECTURES}")
    if(NOT FTDI_TARGET_ARCHS)
        set(FTDI_TARGET_ARCHS "${CMAKE_SYSTEM_PROCESSOR}")
        if(NOT FTDI_TARGET_ARCHS)
            execute_process(COMMAND uname -m OUTPUT_VARIABLE FTDI_TARGET_ARCHS
                OUTPUT_STRIP_TRAILING_WHITESPACE)
        endif()
    endif()
    if(FTDI_TARGET_ARCHS MATCHES "arm64|ARM64|aarch64")
        set(FTDI_BUILD_ARCH "ARM64")
    else()
        set(FTDI_BUILD_ARCH "x64")
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(FTDI_CONFIGURATION "Debug")
    else()
        set(FTDI_CONFIGURATION "Release")
    endif()

    set(FTDI_ARCHIVE_PATH "${CMAKE_SOURCE_DIR}/../third-party/${FTDI_ARCHIVE}")
    set(FTDI_STAGED_LIBRARY
        "${CMAKE_SOURCE_DIR}/__Builds/MacOS/${FTDI_BUILD_ARCH}/${FTDI_CONFIGURATION}/lib/libftd2xx.dylib")
    find_program(FTDI_BASH bash REQUIRED)
    execute_process(
        COMMAND "${FTDI_BASH}" "${CMAKE_SOURCE_DIR}/bootstrap-macos-ftdi.sh"
            "${FTDI_URL}" "${FTDI_ARCHIVE_PATH}" "${FTDI_STAGED_LIBRARY}"
            "${FTDI_TARGET_ARCHS}" "${FTD2XX_LIBRARY}"
        RESULT_VARIABLE FTDI_BOOTSTRAP_RESULT)
    if(NOT FTDI_BOOTSTRAP_RESULT EQUAL 0)
        message(FATAL_ERROR "FTDI macOS bootstrap failed.")
    endif()

    set(FTD2XX_LIBRARY "${FTDI_STAGED_LIBRARY}")
    set(DEBUG_LIB "${FTD2XX_LIBRARY}")
    set(RELEASE_LIB "${FTD2XX_LIBRARY}")
else()
    set(FTDI_URL "https://web.archive.org/web/20250822044524/https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-x86_64-1.4.33.tgz")
    set(FTDI_ARCHIVE "libftd2xx-linux-x86_64-1.4.33.tgz")
    set(DEBUG_LIB   "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Debug/lib/libftd2xx.a")
    set(RELEASE_LIB "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Release/lib/libftd2xx.a")
endif()

if(NOT APPLE)
set(ARCHIVE_PATH "${CMAKE_SOURCE_DIR}/../third-party/${FTDI_ARCHIVE}")
set(TEMP_DIR     "${CMAKE_CURRENT_BINARY_DIR}/ftdi_extract")

set(DOWNLOAD_SUCCESS FALSE)
if(EXISTS "${ARCHIVE_PATH}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar tf "${ARCHIVE_PATH}"
        RESULT_VARIABLE TAR_RESULT OUTPUT_QUIET ERROR_QUIET)
    if(TAR_RESULT EQUAL 0)
        set(DOWNLOAD_SUCCESS TRUE)
        message(STATUS "FTDI: using existing archive at ${ARCHIVE_PATH}")
    else()
        file(REMOVE "${ARCHIVE_PATH}")
    endif()
endif()

if(NOT DOWNLOAD_SUCCESS)
    set(RETRY_COUNT 0)
    while(RETRY_COUNT LESS 3)
        math(EXPR RETRY_COUNT "${RETRY_COUNT} + 1")
        file(DOWNLOAD "${FTDI_URL}" "${ARCHIVE_PATH}" SHOW_PROGRESS STATUS DOWNLOAD_STATUS TIMEOUT 300)
        list(GET DOWNLOAD_STATUS 0 DOWNLOAD_ERROR_CODE)
        if(DOWNLOAD_ERROR_CODE EQUAL 0 AND EXISTS "${ARCHIVE_PATH}")
            execute_process(COMMAND ${CMAKE_COMMAND} -E tar tf "${ARCHIVE_PATH}"
                RESULT_VARIABLE TAR_RESULT OUTPUT_QUIET ERROR_QUIET)
            if(TAR_RESULT EQUAL 0)
                set(DOWNLOAD_SUCCESS TRUE)
                break()
            endif()
        endif()
        if(RETRY_COUNT LESS 3)
            execute_process(COMMAND ${CMAKE_COMMAND} -E sleep 5)
        endif()
    endwhile()
    if(NOT DOWNLOAD_SUCCESS)
        message(FATAL_ERROR
            "Failed to download FTDI archive after ${RETRY_COUNT} attempts.\n"
            "Manually download '${FTDI_ARCHIVE}' from:\n  ${FTDI_URL}\n"
            "Place it at: ${ARCHIVE_PATH}\nThen re-run cmake.")
    endif()
endif()

file(REMOVE_RECURSE "${TEMP_DIR}")
file(MAKE_DIRECTORY "${TEMP_DIR}")
execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf "${ARCHIVE_PATH}" WORKING_DIRECTORY "${TEMP_DIR}")

if(WIN32)
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/lib")
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/lib")
    file(GLOB SOURCE_LIB "${TEMP_DIR}/${FTDI_ZIP_LIB_GLOB}")
    file(GLOB SOURCE_DLL "${TEMP_DIR}/${FTDI_ZIP_DLL_GLOB}")
    if(SOURCE_DLL)
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/bin")
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/bin")
        file(COPY "${SOURCE_DLL}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/bin")
        get_filename_component(SOURCE_DLL_NAME "${SOURCE_DLL}" NAME)
        if(NOT SOURCE_DLL_NAME STREQUAL "ftd2xx.dll")
            file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/bin/${SOURCE_DLL_NAME}"
                        "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/bin/ftd2xx.dll")
        endif()
        file(COPY "${SOURCE_DLL}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/bin")
        if(NOT SOURCE_DLL_NAME STREQUAL "ftd2xx.dll")
            file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/bin/${SOURCE_DLL_NAME}"
                        "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/bin/ftd2xx.dll")
        endif()
        # Also copy into the source/ subtree output bin so qtac-app.exe can find
        # it at runtime and the installer packages it alongside the executable.
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin")
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin")
        file(COPY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/bin/ftd2xx.dll"
             DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin")
        file(COPY "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/bin/ftd2xx.dll"
             DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin")
    endif()
    if(NOT SOURCE_LIB AND FTDI_WIN_ARCH STREQUAL "x64")
        file(GLOB SOURCE_LIB "${TEMP_DIR}/Static/amd64/ftd2xx.lib")
    endif()
    if(NOT SOURCE_LIB)
        message(FATAL_ERROR "FTDI ${FTDI_WIN_ARCH} lib not found in the downloaded CDM package.")
    endif()
    file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/lib")
    file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/lib")
    get_filename_component(SOURCE_LIB_NAME "${SOURCE_LIB}" NAME)
    if(NOT SOURCE_LIB_NAME STREQUAL "ftd2xx.lib")
        file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Debug/lib/${SOURCE_LIB_NAME}"   "${DEBUG_LIB}")
        file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/${FTDI_WIN_ARCH}/Release/lib/${SOURCE_LIB_NAME}" "${RELEASE_LIB}")
    endif()
else()
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Debug/lib")
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Release/lib")
    file(GLOB SOURCE_LIB "${TEMP_DIR}/*/libftd2xx-static.a")
    file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Debug/lib")
    file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Release/lib")
    file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Debug/lib/libftd2xx-static.a"   "${DEBUG_LIB}")
    file(RENAME "${CMAKE_SOURCE_DIR}/../__Builds/Linux/Release/lib/libftd2xx-static.a" "${RELEASE_LIB}")
endif()
file(REMOVE_RECURSE "${TEMP_DIR}")
endif()

if(WIN32)
    add_library(ftd2xx_debug   STATIC IMPORTED GLOBAL)
    add_library(ftd2xx_release STATIC IMPORTED GLOBAL)
    set_target_properties(ftd2xx_debug   PROPERTIES IMPORTED_LOCATION "${DEBUG_LIB}")
    set_target_properties(ftd2xx_release PROPERTIES IMPORTED_LOCATION "${RELEASE_LIB}")
elseif(APPLE)
    add_library(ftd2xx SHARED IMPORTED GLOBAL)
    set_target_properties(ftd2xx PROPERTIES
        IMPORTED_LOCATION_DEBUG   "${DEBUG_LIB}"
        IMPORTED_LOCATION_RELEASE "${RELEASE_LIB}"
        IMPORTED_LOCATION         "${RELEASE_LIB}")
else()
    add_library(ftd2xx STATIC IMPORTED GLOBAL)
    set_target_properties(ftd2xx PROPERTIES
        IMPORTED_LOCATION_DEBUG   "${DEBUG_LIB}"
        IMPORTED_LOCATION_RELEASE "${RELEASE_LIB}"
        IMPORTED_LOCATION         "${RELEASE_LIB}")
endif()

function(link_ftd2xx target_name)
    if(WIN32)
        target_link_libraries(${target_name} PRIVATE
            $<$<CONFIG:Debug>:ftd2xx_debug>
            $<$<CONFIG:Release>:ftd2xx_release>)
    elseif(APPLE)
        target_link_libraries(${target_name} PRIVATE ftd2xx)
    else()
        target_link_libraries(${target_name} PRIVATE ftd2xx pthread dl)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# hidapi — fetched here (mirrors third-party/CMakeLists.txt)
# ---------------------------------------------------------------------------
include(FetchContent)
set(HIDAPI_BUILD_HIDTEST OFF CACHE BOOL "" FORCE)
set(HIDAPI_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS    OFF CACHE BOOL "Build dependencies as static libraries" FORCE)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(HIDAPI_WITH_HIDRAW ON  CACHE BOOL "" FORCE)
    set(HIDAPI_WITH_LIBUSB OFF CACHE BOOL "" FORCE)
endif()
FetchContent_Declare(
    hidapi
    GIT_REPOSITORY https://github.com/libusb/hidapi.git
    GIT_TAG        hidapi-0.15.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(hidapi)

# ---------------------------------------------------------------------------
# Boost — download the full 1.78.0 headers-only tarball via FetchContent.
# We use the complete tarball rather than individual per-module repos because
# boost::json has an extensive transitive dependency tree within the
# superproject; fetching them individually requires resolving every
# subdependency manually. The tarball download is cached after the first run.
# BOOST_ALL_NO_LIB disables Windows auto-link pragmas for any precompiled lib.
# ---------------------------------------------------------------------------
cmake_policy(PUSH)
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_Declare(
    boost
    URL      https://archives.boost.io/release/1.78.0/source/boost_1_78_0.tar.gz
    URL_HASH SHA256=94ced8b72956591c4775ae2207a9763d3600b30d9d7446562c552f0a14a63be7
)
FetchContent_GetProperties(boost)
if(NOT boost_POPULATED)
    FetchContent_Populate(boost)
endif()
cmake_policy(POP)

add_library(boost_headers INTERFACE)
target_include_directories(boost_headers INTERFACE "${boost_SOURCE_DIR}")

# ---------------------------------------------------------------------------
# Output directories — must be set at this scope so all subdirectories
# (library, app, tacdev, test) inherit the same output paths.
# This mirrors the logic in library/cmake/QtacCommon.cmake (QTAC_WINTARGET).
# ---------------------------------------------------------------------------
if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(_QTAC_WINTARGET "Win32")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64" OR CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64")
        set(_QTAC_WINTARGET "ARM64")
    else()
        set(_QTAC_WINTARGET "x64")
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/${_QTAC_WINTARGET}/Debug")
    else()
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/${_QTAC_WINTARGET}/Release")
    endif()
elseif(APPLE)
    if(CMAKE_OSX_ARCHITECTURES MATCHES "arm64"
        OR CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|arm64|aarch64")
        set(_QTAC_MACOS_ARCH "ARM64")
    else()
        set(_QTAC_MACOS_ARCH "x64")
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/MacOS/${_QTAC_MACOS_ARCH}/Debug")
    else()
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/MacOS/${_QTAC_MACOS_ARCH}/Release")
    endif()
else()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/Linux/Debug")
    else()
        set(_QTAC_OUTDIR "${CMAKE_SOURCE_DIR}/__Builds/Linux/Release")
    endif()
endif()
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${_QTAC_OUTDIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${_QTAC_OUTDIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${_QTAC_OUTDIR}/lib")
if(APPLE)
    list(APPEND CMAKE_BUILD_RPATH "${_QTAC_OUTDIR}/lib")
endif()

# ---------------------------------------------------------------------------
# Subtargets
# ---------------------------------------------------------------------------
add_subdirectory(library)
add_subdirectory(tacdev)
add_subdirectory(tools/taccl)
add_subdirectory(tools/update-device-list)
add_subdirectory(test)

if(WIN32)
    add_subdirectory(tools/ftdi-check)
endif()
