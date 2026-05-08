# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22)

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

    set(DEBUG_LIB "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/lib/ftd2xx.lib")
    set(RELEASE_LIB "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/lib/ftd2xx.lib")
elseif(APPLE)
    set(FTDI_DMG "D2XX1.4.30.dmg")
    set(FTDI_URL "https://ftdichip.com/wp-content/uploads/2024/04/${FTDI_DMG}")
    set(FTDI_ARCHIVE "${FTDI_DMG}")
    set(DEBUG_LIB "${CMAKE_SOURCE_DIR}/__Builds/macOS/Debug/lib/libftd2xx.a")
    set(RELEASE_LIB "${CMAKE_SOURCE_DIR}/__Builds/macOS/Release/lib/libftd2xx.a")
else()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
        set(FTDI_URL "https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-arm-v8-1.4.33.tgz")
        set(FTDI_ARCHIVE "libftd2xx-linux-arm-v8-1.4.33.tgz")
    else()
        set(FTDI_URL "https://web.archive.org/web/20250822044524/https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-x86_64-1.4.33.tgz")
        set(FTDI_ARCHIVE "libftd2xx-linux-x86_64-1.4.33.tgz")
    endif()
    set(DEBUG_LIB "${CMAKE_SOURCE_DIR}/__Builds/Linux/Debug/lib/libftd2xx.a")
    set(RELEASE_LIB "${CMAKE_SOURCE_DIR}/__Builds/Linux/Release/lib/libftd2xx.a")
endif()

set(ARCHIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/${FTDI_ARCHIVE}")
set(TEMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/temp_extract")

set(DOWNLOAD_SUCCESS FALSE)

if(EXISTS "${ARCHIVE_PATH}")
    if(APPLE)
        # The macOS payload is a disk image; `cmake -E tar tf` cannot list it,
        # so an existing DMG is trusted rather than validated and deleted.
        set(DOWNLOAD_SUCCESS TRUE)
        message(STATUS "FTDI: using existing archive at ${ARCHIVE_PATH}")
    else()
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E tar tf "${ARCHIVE_PATH}"
            RESULT_VARIABLE TAR_RESULT OUTPUT_QUIET ERROR_QUIET)
        if(TAR_RESULT EQUAL 0)
            set(DOWNLOAD_SUCCESS TRUE)
            message(STATUS "FTDI: using existing archive at ${ARCHIVE_PATH}")
        else()
            file(REMOVE "${ARCHIVE_PATH}")
        endif()
    endif()
endif()

if(NOT DOWNLOAD_SUCCESS)
    if(APPLE)
        file(DOWNLOAD "${FTDI_URL}" "${ARCHIVE_PATH}" SHOW_PROGRESS STATUS DOWNLOAD_STATUS TIMEOUT 300)
        list(GET DOWNLOAD_STATUS 0 DOWNLOAD_ERROR_CODE)
        if(NOT DOWNLOAD_ERROR_CODE EQUAL 0 OR NOT EXISTS "${ARCHIVE_PATH}")
            message(FATAL_ERROR
                "Failed to download FTDI D2XX for macOS from:\n"
                "  ${FTDI_URL}\n"
                "Place the downloaded file at:\n"
                "  ${ARCHIVE_PATH}\n"
                "Then re-run cmake.")
        endif()
    else()
        set(RETRY_COUNT 0)
        while(RETRY_COUNT LESS 3)
            math(EXPR RETRY_COUNT "${RETRY_COUNT} + 1")
            file(DOWNLOAD "${FTDI_URL}" "${ARCHIVE_PATH}" SHOW_PROGRESS STATUS DOWNLOAD_STATUS TIMEOUT 300)
            list(GET DOWNLOAD_STATUS 0 DOWNLOAD_ERROR_CODE)
            if(DOWNLOAD_ERROR_CODE EQUAL 0 AND EXISTS "${ARCHIVE_PATH}")
                execute_process(COMMAND ${CMAKE_COMMAND} -E tar tf "${ARCHIVE_PATH}" RESULT_VARIABLE TAR_RESULT OUTPUT_QUIET ERROR_QUIET)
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
                "Failed to download the FTDI library archive after ${RETRY_COUNT} attempts.\n"
                "Manually download '${FTDI_ARCHIVE}' from:\n"
                "  ${FTDI_URL}\n"
                "Place the downloaded file at:\n"
                "  ${ARCHIVE_PATH}\n"
                "Then re-run cmake.")
        endif()
    endif()
endif()

if(APPLE)
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/macOS/Debug/lib")
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/macOS/Release/lib")
    execute_process(
        COMMAND hdiutil attach -readonly -nobrowse "${ARCHIVE_PATH}"
        OUTPUT_VARIABLE HDIUTIL_OUTPUT OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REGEX MATCH "/Volumes/[^\n\t ]*" MOUNT_POINT "${HDIUTIL_OUTPUT}")
    string(STRIP "${MOUNT_POINT}" MOUNT_POINT)
    execute_process(
        COMMAND find "${MOUNT_POINT}" -name "libftd2xx.a"
        OUTPUT_VARIABLE MACOS_LIB OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT MACOS_LIB)
        execute_process(COMMAND hdiutil detach "${MOUNT_POINT}")
        message(FATAL_ERROR "libftd2xx.a not found in FTDI DMG at ${MOUNT_POINT}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E copy "${MACOS_LIB}" "${DEBUG_LIB}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E copy "${MACOS_LIB}" "${RELEASE_LIB}")
    execute_process(COMMAND hdiutil detach "${MOUNT_POINT}")
else()
    file(REMOVE_RECURSE "${TEMP_DIR}")
    file(MAKE_DIRECTORY "${TEMP_DIR}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf "${ARCHIVE_PATH}" WORKING_DIRECTORY "${TEMP_DIR}")

    if(WIN32)
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/lib")
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/lib")
        file(GLOB SOURCE_LIB "${TEMP_DIR}/${FTDI_ZIP_LIB_GLOB}")

        file(GLOB SOURCE_DLL "${TEMP_DIR}/${FTDI_ZIP_DLL_GLOB}")
        if(SOURCE_DLL)
            file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin")
            file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin")
            file(COPY "${SOURCE_DLL}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin")
            get_filename_component(SOURCE_DLL_NAME "${SOURCE_DLL}" NAME)
            if(NOT SOURCE_DLL_NAME STREQUAL "ftd2xx.dll")
                file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin/${SOURCE_DLL_NAME}" "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/bin/ftd2xx.dll")
            endif()
            file(COPY "${SOURCE_DLL}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin")
            if(NOT SOURCE_DLL_NAME STREQUAL "ftd2xx.dll")
                file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin/${SOURCE_DLL_NAME}" "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/bin/ftd2xx.dll")
            endif()
        endif()

        if(NOT SOURCE_LIB AND FTDI_WIN_ARCH STREQUAL "x64")
            file(GLOB SOURCE_LIB "${TEMP_DIR}/Static/amd64/ftd2xx.lib")
        endif()
        if(NOT SOURCE_LIB)
            message(FATAL_ERROR
                "FTDI ${FTDI_WIN_ARCH} lib not found in the downloaded CDM package.\n"
                "Manually download '${FTDI_ARCHIVE}' from:\n"
                "  ${FTDI_URL}\n"
                "Place the downloaded file at:\n"
                "  ${ARCHIVE_PATH}\n"
                "Then re-run cmake.")
        endif()
        file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/lib")
        file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/lib")
        get_filename_component(SOURCE_LIB_NAME "${SOURCE_LIB}" NAME)
        if(NOT SOURCE_LIB_NAME STREQUAL "ftd2xx.lib")
            file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Debug/lib/${SOURCE_LIB_NAME}" "${DEBUG_LIB}")
            file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/${FTDI_WIN_ARCH}/Release/lib/${SOURCE_LIB_NAME}" "${RELEASE_LIB}")
        endif()
    else()
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/Linux/Debug/lib")
        file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/__Builds/Linux/Release/lib")
        file(GLOB_RECURSE SOURCE_LIB "${TEMP_DIR}/libftd2xx-static.a")
        if(NOT SOURCE_LIB)
            message(FATAL_ERROR "libftd2xx-static.a not found in downloaded FTDI archive")
        endif()
        file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/Linux/Debug/lib")
        file(COPY "${SOURCE_LIB}" DESTINATION "${CMAKE_SOURCE_DIR}/__Builds/Linux/Release/lib")
        file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/Linux/Debug/lib/libftd2xx-static.a" "${DEBUG_LIB}")
        file(RENAME "${CMAKE_SOURCE_DIR}/__Builds/Linux/Release/lib/libftd2xx-static.a" "${RELEASE_LIB}")
    endif()

    file(REMOVE_RECURSE "${TEMP_DIR}")
endif()

if(WIN32)
    add_library(ftd2xx_debug STATIC IMPORTED GLOBAL)
    add_library(ftd2xx_release STATIC IMPORTED GLOBAL)
    set_target_properties(ftd2xx_debug PROPERTIES IMPORTED_LOCATION "${DEBUG_LIB}")
    set_target_properties(ftd2xx_release PROPERTIES IMPORTED_LOCATION "${RELEASE_LIB}")
else()
    add_library(ftd2xx STATIC IMPORTED GLOBAL)
    set_target_properties(ftd2xx PROPERTIES
        IMPORTED_LOCATION_DEBUG   "${DEBUG_LIB}"
        IMPORTED_LOCATION_RELEASE "${RELEASE_LIB}"
        IMPORTED_LOCATION         "${RELEASE_LIB}"
    )
    if(APPLE)
        set_target_properties(ftd2xx PROPERTIES
            INTERFACE_LINK_LIBRARIES "-framework CoreFoundation;-framework IOKit")
    endif()
endif()

install(FILES "${RELEASE_LIB}" DESTINATION ${CMAKE_INSTALL_LIBDIR})

function(link_ftd2xx target_name)
    if(WIN32)
        target_link_libraries(${target_name} PRIVATE $<$<CONFIG:Debug>:ftd2xx_debug> $<$<CONFIG:Release>:ftd2xx_release>)
    elseif(APPLE)
        target_link_libraries(${target_name} PRIVATE ftd2xx)
    else()
        target_link_libraries(${target_name} PRIVATE ftd2xx pthread dl)
    endif()
endfunction()

include(FetchContent)
set(HIDAPI_BUILD_HIDTEST OFF CACHE BOOL "" FORCE)
set(HIDAPI_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build dependencies as static libraries" FORCE)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(HIDAPI_WITH_HIDRAW ON CACHE BOOL "" FORCE)
    set(HIDAPI_WITH_LIBUSB OFF CACHE BOOL "" FORCE)
endif()
FetchContent_Declare(
    hidapi
    GIT_REPOSITORY https://github.com/libusb/hidapi.git
    GIT_TAG        hidapi-0.15.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(hidapi)
