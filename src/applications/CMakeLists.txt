# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.24)
project(applications VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core)

qt_standard_project_setup(REQUIRES 6.8)

option(DEPLOY_APPS "Run macdeployqt/windeployqt to create self-contained app bundles (slow)" OFF)

if(APPLE)
    # Add the Qt frameworks directory to the install rpath so apps can find Qt
    # frameworks at runtime without a full macdeployqt deployment.
    get_filename_component(_qt_lib_dir "${Qt6Core_DIR}/../../" ABSOLUTE)
    list(APPEND CMAKE_INSTALL_RPATH "${_qt_lib_dir}")
endif()

# Qt 6.3/6.4 use FILENAME_VARIABLE; Qt 6.5+ renamed it to OUTPUT_SCRIPT.
# On Linux, system installs use system-provided Qt shared libraries;
# running the deploy tool would copy system libs into /usr/local which is wrong.
# On Windows/macOS the deploy step is opt-in via -DDEPLOY_APPS=ON (or --deploy
# in build.sh/build.bat) to avoid slow macdeployqt/windeployqt runs during
# routine testing.
macro(qtac_deploy_app target)
    if(DEPLOY_APPS AND (WIN32 OR APPLE))
        if(Qt6Core_VERSION VERSION_GREATER_EQUAL "6.5")
            qt_generate_deploy_app_script(
                TARGET ${target}
                OUTPUT_SCRIPT deploy_script
                NO_UNSUPPORTED_PLATFORM_ERROR
            )
        else()
            qt_generate_deploy_app_script(
                TARGET ${target}
                FILENAME_VARIABLE deploy_script
                NO_UNSUPPORTED_PLATFORM_ERROR
            )
        endif()
        install(SCRIPT ${deploy_script})
    endif()
endmacro()

if(UNIX AND NOT APPLE)
    # Install a qt.conf pointing to the Qt plugins directory used at build time.
    # Without this, installed binaries report an empty plugin path and fail to
    # start. Works for both apt Qt (/usr/lib/.../qt6/plugins) and aqtinstall.
    get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
    execute_process(
        COMMAND "${_qmake}" -query QT_INSTALL_PLUGINS
        OUTPUT_VARIABLE _qt_plugins_dir
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/qt.conf"
        "[Paths]\nPlugins=${_qt_plugins_dir}\n"
    )
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qt.conf"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

add_subdirectory(devlist)
add_subdirectory(tacdump)
add_subdirectory(ftdi-check)
add_subdirectory(updatedevicelist)
add_subdirectory(device-catalog)
add_subdirectory(test-automation-controller)
add_subdirectory(tac-configuration-editor)
add_subdirectory(programmers)
