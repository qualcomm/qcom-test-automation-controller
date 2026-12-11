#!/bin/bash

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

set -e

PRISTINE=1
BUILD_UI=ON
BUILD_DEBUG=0
INSTALL=0
DEPLOY=0

for arg in "$@"; do
    case "$arg" in
        --pristine)    PRISTINE=1 ;;
        --incremental) PRISTINE=0 ;;
        --no-gui)      BUILD_UI=OFF ;;
        --debug)       BUILD_DEBUG=1 ;;
        --install)     INSTALL=1 ;;
        --deploy)      DEPLOY=1 ;;
        *)
            echo "Usage: $0 [--pristine|--incremental] [--no-gui] [--debug] [--install] [--deploy]"
            echo "  --pristine     Delete build/, __Builds/, and cached downloads (default)"
            echo "  --incremental  Reuse existing build tree and downloaded libraries"
            echo "  --no-gui       Build just low-level libraries without the UI application"
            echo "  --debug        Also build Debug configuration (Release is always built)"
            echo "  --install      Install libraries, headers, applications, and configs"
            echo "                 (installs to CMAKE_INSTALL_PREFIX, default: /usr/local)"
            echo "  --deploy       Bundle Qt dependencies into each app (slow; for distribution)"
            exit 1 ;;
    esac
done

if [ -z "$QTBIN" ]; then
    echo ""
    echo "ERROR: QTBIN is not set."
    echo "       QTBIN must point to the Qt bin directory, e.g.:"
    echo "         export QTBIN=/path/to/Qt/<version>/gcc_64/bin"
    echo "       Then re-run this script."
    exit 1
fi

if [ ! -d "$QTBIN" ]; then
    echo ""
    echo "ERROR: QTBIN directory does not exist: $QTBIN"
    echo "       Install Qt 6.8+ from your distribution's packages, Homebrew, or the"
    echo "       Qt Online Installer (https://www.qt.io/download-qt-installer-oss),"
    echo "       then update QTBIN."
    exit 1
fi

# Identify a Qt bin directory by the tools it contains rather than by its path.
# A distro Qt (/usr/lib/qt6/bin), a Homebrew Qt, and a Qt Online Installer
# prefix (gcc_64/bin, macos/bin) are all valid and none share a path pattern.
if [ ! -x "$QTBIN/qmake6" ] && [ ! -x "$QTBIN/qmake" ]; then
    echo ""
    echo "ERROR: QTBIN does not look like a Qt bin directory (no qmake6 or qmake)."
    echo "       QTBIN is currently: $QTBIN"
    echo "       Point it at the bin/ directory of a Qt 6.8+ installation, e.g.:"
    echo "         export QTBIN=/usr/lib/qt6/bin                  # distribution Qt"
    echo "         export QTBIN=\$(brew --prefix qt)/bin           # Homebrew, macOS"
    echo "         export QTBIN=~/Qt/<version>/gcc_64/bin         # Qt installer, Linux"
    echo "         export QTBIN=~/Qt/<version>/macos/bin          # Qt installer, macOS"
    exit 1
fi

if ! command -v ninja &>/dev/null; then
    echo ""
    echo "ERROR: ninja not found in PATH."
    echo "       Install ninja via your package manager, e.g.:"
    echo "         sudo apt install ninja-build"
    echo "       Or via the Qt installer (Tools > Ninja)."
    exit 1
fi

export PATH="$QTBIN:$PATH"

###############################################################################
# Platform / distro detection
#
# Qualifying the build and output trees by distro ID keeps side-by-side
# container builds (and a macOS build on the same checkout) from colliding.
# BUILD_OUTPUT_DIR must track the CONFIGURATION set in the Common.cmake files.
###############################################################################

case "$(uname)" in
    Linux)
        DISTRO=$(. /etc/os-release && echo "$ID")
        CMAKE_DISTRO_FLAG="-DLINUX_DISTRO=${DISTRO}"
        BUILD_OUTPUT_DIR="Linux-${DISTRO}"
        NPROC=$(nproc)
        ;;
    Darwin)
        DISTRO="macOS"
        CMAKE_DISTRO_FLAG=""
        BUILD_OUTPUT_DIR="macOS"
        NPROC=$(sysctl -n hw.logicalcpu)
        ;;
    *)
        echo "Unsupported platform: $(uname)"
        exit 1
        ;;
esac

###############################################################################
# Clean start
###############################################################################

if [ "$PRISTINE" -eq 1 ]; then
    rm -rf build/${DISTRO} __Builds/${BUILD_OUTPUT_DIR}
    rm -f third-party/*.tgz third-party/*.zip
fi

###############################################################################
# Debug Build (opt-in via --debug; Release is always built)
###############################################################################

if [ "$BUILD_DEBUG" -eq 1 ]; then
    cmake -S . -B "build/${DISTRO}/Debug" \
        -DCMAKE_PREFIX_PATH="$(dirname "$QTBIN")" \
        -DCMAKE_COLOR_DIAGNOSTICS=ON \
        -DCMAKE_GENERATOR=Ninja \
        -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_CXX_FLAGS_INIT=-DQT_QML_DEBUG \
        -DBUILD_UI=${BUILD_UI} \
        -DDEPLOY_APPS=OFF \
        ${CMAKE_DISTRO_FLAG}
    cmake --build "build/${DISTRO}/Debug" --parallel "${NPROC}"
fi

###############################################################################
# Release Build
###############################################################################

if [ "$DEPLOY" -eq 1 ]; then
    DEPLOY_APPS_FLAG=ON
else
    DEPLOY_APPS_FLAG=OFF
fi

cmake -S . -B "build/${DISTRO}/Release" \
    -DCMAKE_PREFIX_PATH="$(dirname "$QTBIN")" \
    -DCMAKE_COLOR_DIAGNOSTICS=ON \
    -DCMAKE_GENERATOR=Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_UI=${BUILD_UI} \
    -DDEPLOY_APPS=${DEPLOY_APPS_FLAG} \
    ${CMAKE_DISTRO_FLAG}
cmake --build "build/${DISTRO}/Release" --parallel "${NPROC}"

###############################################################################
# Install (opt-in via --install)
###############################################################################

if [ "$INSTALL" -eq 1 ]; then
    sudo cmake --install "build/${DISTRO}/Release"
fi

###############################################################################
# Qt Runtime Deployment
#
# Only meaningful for a GUI build: --no-gui builds no Qt GUI applications, so
# there is nothing to bundle the Qt Gui/Widgets/Multimedia stack for.
###############################################################################

if [ "$BUILD_UI" = "OFF" ]; then
    echo ""
    echo "--no-gui: skipping Qt runtime deployment (no GUI applications were built)."
    echo "Check __Builds directory"
    exit 0
fi

if [ "$DEPLOY" -ne 1 ]; then
    echo ""
    echo "Skipping Qt runtime bundling; the applications will use the system Qt."
    echo "Re-run with --deploy to bundle the Qt runtime for distribution."
    echo "Check __Builds directory"
    exit 0
fi

###############################################################################
# macOS deploys through CMake, not through this section
#
# The qtac_deploy_app macro registers a macdeployqt script via install(SCRIPT),
# so bundling happens during installation. Everything below is Linux-specific
# (ldd, .so, find -executable) and would misbehave on macOS.
###############################################################################

if [ "$(uname)" = "Darwin" ]; then
    if [ "$INSTALL" -eq 1 ]; then
        echo ""
        echo "macOS: Qt frameworks were bundled by macdeployqt during the install step."
        echo "Check __Builds directory"
        exit 0
    fi
    echo ""
    echo "ERROR: --deploy takes effect during installation on macOS."
    echo "       macdeployqt runs from the CMake install script, so the app"
    echo "       bundles in __Builds are not self-contained without it."
    echo "       Re-run as: ./build.sh --deploy --install"
    exit 1
fi

echo ""
echo "=========================================================="
echo "Deploying Qt Runtime"
echo "=========================================================="

# Ask Qt where its libraries and plugins actually live rather than assuming the
# Qt Online Installer layout (<prefix>/lib, <prefix>/plugins). A distribution
# Qt reports a multiarch libdir such as /usr/lib/x86_64-linux-gnu and keeps
# plugins under <libdir>/qt6/plugins.
QMAKE="$QTBIN/qmake6"
[ -x "$QMAKE" ] || QMAKE="$QTBIN/qmake"

QT_LIB_DIR="$("$QMAKE" -query QT_INSTALL_LIBS)"
QT_PLUGIN_SRC_DIR="$("$QMAKE" -query QT_INSTALL_PLUGINS)"

# Bundling a distribution Qt is not possible: its libdir is the system libdir,
# so following dependencies would copy glibc, libstdc++ and the rest of the
# system into the build tree. Such a build already has Qt available system-wide
# and needs no bundling; distribution packaging should depend on the Qt packages
# instead.
case "$QT_LIB_DIR" in
    /lib|/lib64|/usr/lib|/usr/lib64|/usr/lib/*-linux-gnu|/usr/local/lib|/usr/local/lib64)
        echo ""
        echo "ERROR: --deploy cannot bundle a distribution Qt."
        echo "       Qt reports its libraries in a shared system directory:"
        echo "         $QT_LIB_DIR"
        echo "       Copying dependencies from there would pull the system C and"
        echo "       C++ libraries into the build tree."
        echo ""
        echo "       Build without --deploy to run against the system Qt, or point"
        echo "       QTBIN at a relocatable Qt (Qt Online Installer or aqtinstall)"
        echo "       to produce a self-contained tree for distribution."
        exit 1
        ;;
esac

DEPLOY_BIN_DIR="__Builds/${BUILD_OUTPUT_DIR}/Release/bin"
DEPLOY_LIB_DIR="__Builds/${BUILD_OUTPUT_DIR}/Release/lib"
DEPLOY_PLUGIN_DIR="__Builds/${BUILD_OUTPUT_DIR}/Release/plugins"

mkdir -p "$DEPLOY_LIB_DIR"
mkdir -p "$DEPLOY_PLUGIN_DIR"

declare -A COPIED

copy_qt_dependency()
{
    local dep="$1"

    [ -e "$dep" ] || return

    case "$dep" in
        "$QT_LIB_DIR"/*)
            ;;
        *)
            return
            ;;
    esac

    local real_dep
    real_dep="$(readlink -f "$dep")"

    if [ -n "${COPIED[$real_dep]:-}" ]; then
        return
    fi

    COPIED["$real_dep"]=1

    echo "Copying $(basename "$real_dep")"

    #
    # Copy the real library file
    #
    cp -a "$real_dep" "$DEPLOY_LIB_DIR/" \
        2>/dev/null || true

    #
    # Copy all symlinks belonging to this library
    #
    local base_lib
    base_lib="$(basename "$real_dep")"
    base_lib="${base_lib%%.so*}"

    find "$QT_LIB_DIR" \
        -maxdepth 1 \
        -name "${base_lib}.so*" \
        -exec cp -a {} "$DEPLOY_LIB_DIR/" \; \
        2>/dev/null || true

    #
    # Recurse through dependencies
    #
    while read -r child
    do
        [ -e "$child" ] && copy_qt_dependency "$child"
    done < <(
        ldd "$real_dep" 2>/dev/null |
        awk '/=>/ {print $3}'
    )
}

echo ""
echo "Scanning executables..."

find "$DEPLOY_BIN_DIR" -type f -executable | while read -r exe
do
    echo ""
    echo "Analyzing: $exe"

    while read -r dep
    do
        [ -f "$dep" ] && copy_qt_dependency "$dep"
    done < <(
        ldd "$exe" |
        awk '/=>/ {print $3}'
    )
done

###############################################################################
# Deploy Qt Plugins
###############################################################################

echo ""
echo "Deploying Qt plugins..."

for plugin_dir in \
    iconengines \
    imageformats \
    multimedia \
    platforminputcontexts \
    platforms \
    platformthemes \
    xcbglintegrations
do
    if [ -d "$QT_PLUGIN_SRC_DIR/$plugin_dir" ]; then

        mkdir -p "$DEPLOY_PLUGIN_DIR/$plugin_dir"

        echo "Copying plugin directory: $plugin_dir"

        cp -a \
            "$QT_PLUGIN_SRC_DIR/$plugin_dir/." \
            "$DEPLOY_PLUGIN_DIR/$plugin_dir/"
    fi
done

###############################################################################
# Scan Qt Plugin Dependencies
###############################################################################

echo ""
echo "Scanning Qt plugin dependencies..."

find "$DEPLOY_PLUGIN_DIR" -type f -name "*.so*" | while read -r plugin
do
    while read -r dep
    do
        [ -e "$dep" ] && copy_qt_dependency "$dep"

    done < <(
        ldd "$plugin" 2>/dev/null |
        awk '/=>/ {print $3}'
    )
done

###############################################################################
# Ensure Qt XCB Support Libraries Are Present
###############################################################################

echo ""
echo "Checking for Qt XCB support libraries..."

find "$QT_LIB_DIR" \
     -maxdepth 1 \
     -name "libQt6XcbQpa.so*" \
     -exec cp -a {} "$DEPLOY_LIB_DIR/" \;

echo "Qt XCB support libraries copied."

###############################################################################
# Copy Qt Runtime Libraries
###############################################################################

echo ""
echo "Copying Qt runtime libraries..."

find "$QT_LIB_DIR" \
    -maxdepth 1 \
    -name "libQt6*.so*" \
    -exec cp -a {} "$DEPLOY_LIB_DIR/" \;

echo "Qt runtime libraries copied."


# FFmpeg libraries required by plugins/multimedia/libffmpegmediaplugin.so.
# The ldd plugin scan above cannot resolve them (they show as "not found" relative
# to the deploy dir), so copy them explicitly; mirrors the Windows av*/sw* DLLs.
for ff_lib in libavcodec.so libavformat.so libavutil.so libswresample.so libswscale.so; do
    find "$QT_LIB_DIR" -maxdepth 1 -name "${ff_lib}*" -exec cp -a {} "$DEPLOY_LIB_DIR/" \; 2>/dev/null || true
done

###############################################################################
# Deploy ICU Libraries (extra safety)
###############################################################################

echo ""
echo "Checking ICU libraries..."

for icu_lib in \
    libicui18n.so \
    libicuuc.so \
    libicudata.so
do
    find "$QT_LIB_DIR" -name "${icu_lib}*" 2>/dev/null | while read -r f
    do
        cp -a "$f" "$DEPLOY_LIB_DIR/" \
            2>/dev/null || true
    done
done

###############################################################################
# Validate deployment
###############################################################################

echo ""
echo "Checking for broken library symlinks..."

BROKEN_SYMLINKS=$(find "$DEPLOY_LIB_DIR" -xtype l 2>/dev/null || true)

if [ -n "$BROKEN_SYMLINKS" ]; then

    echo ""
    echo "ERROR: Broken library symlinks detected:"
    echo "$BROKEN_SYMLINKS"
    exit 1

fi

echo "No broken library symlinks detected."

###############################################################################
# Summary
###############################################################################

echo ""
echo "=========================================================="
echo "Qt Deployment Complete"
echo "=========================================================="

echo ""
echo "Release Output:"
echo "  __Builds/${BUILD_OUTPUT_DIR}/Release"

echo ""
echo "Libraries:"
echo "  $DEPLOY_LIB_DIR"

echo ""
echo "Plugins:"
echo "  $DEPLOY_PLUGIN_DIR"

echo ""
echo "Library Count:"
find "$DEPLOY_LIB_DIR" -type f | wc -l

echo ""
echo "Plugin Count:"
find "$DEPLOY_PLUGIN_DIR" -type f | wc -l

echo ""
echo "Check __Builds directory"
