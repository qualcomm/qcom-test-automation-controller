#!/usr/bin/env bash

set -euo pipefail

if [[ $# -ne 5 ]]; then
    echo "Usage: $0 <url> <archive-path> <staged-library> <architectures> <source-library>" >&2
    exit 2
fi

FTDI_URL="$1"
FTDI_ARCHIVE="$2"
FTDI_STAGED_LIBRARY="$3"
FTDI_ARCHITECTURES="$4"
FTDI_SOURCE_LIBRARY="$5"
DOWNLOAD_TMP="${FTDI_ARCHIVE}.download.$$"
MOUNT_DIR=""
EXTRACT_DIR=""
MOUNTED=0

cleanup() {
    if [[ "$MOUNTED" -eq 1 ]]; then
        hdiutil detach "$MOUNT_DIR" -quiet || true
    fi
    [[ -z "$MOUNT_DIR" ]] || rm -rf "$MOUNT_DIR"
    [[ -z "$EXTRACT_DIR" ]] || rm -rf "$EXTRACT_DIR"
    rm -f "$DOWNLOAD_TMP"
}
trap cleanup EXIT

for tool in hdiutil curl lipo install_name_tool; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: Required tool '$tool' was not found in PATH." >&2
        exit 1
    fi
done

if [[ -z "$FTDI_SOURCE_LIBRARY" ]]; then
    mkdir -p "$(dirname "$FTDI_ARCHIVE")"
    if ! hdiutil imageinfo "$FTDI_ARCHIVE" >/dev/null 2>&1; then
        echo "Downloading FTDI D2XX macOS package..."
        if ! curl --fail --location --retry 3 --retry-delay 2 \
            --user-agent "qcom-test-automation-controller/1.0" \
            --output "$DOWNLOAD_TMP" "$FTDI_URL"; then
            echo "ERROR: Failed to download FTDI D2XX package from:" >&2
            echo "  $FTDI_URL" >&2
            exit 1
        fi
        if ! hdiutil imageinfo "$DOWNLOAD_TMP" >/dev/null 2>&1; then
            echo "ERROR: Downloaded FTDI package is not a valid DMG." >&2
            exit 1
        fi
        mv "$DOWNLOAD_TMP" "$FTDI_ARCHIVE"
    else
        echo "Using cached FTDI D2XX package: $FTDI_ARCHIVE"
    fi

    MOUNT_DIR="$(mktemp -d "${TMPDIR:-/tmp}/ftdi-d2xx-mount.XXXXXX")"
    EXTRACT_DIR="$(mktemp -d "${TMPDIR:-/tmp}/ftdi-d2xx-expand.XXXXXX")"
    if ! hdiutil attach "$FTDI_ARCHIVE" -readonly -nobrowse -mountpoint "$MOUNT_DIR" >/dev/null; then
        echo "ERROR: Could not mount FTDI D2XX package: $FTDI_ARCHIVE" >&2
        exit 1
    fi
    MOUNTED=1

    FTDI_SOURCE_LIBRARY="$(find "$MOUNT_DIR" -type f -name 'libftd2xx*.dylib' -print -quit || true)"
    if [[ -z "$FTDI_SOURCE_LIBRARY" ]]; then
        FTDI_PACKAGE="$(find "$MOUNT_DIR" \( -type d -o -type f \) -name '*.pkg' -print -quit || true)"
        if [[ -n "$FTDI_PACKAGE" ]]; then
            pkgutil --expand-full "$FTDI_PACKAGE" "$EXTRACT_DIR/package"
            FTDI_SOURCE_LIBRARY="$(find "$EXTRACT_DIR/package" -type f -name 'libftd2xx*.dylib' -print -quit || true)"
        fi
    fi
    if [[ -z "$FTDI_SOURCE_LIBRARY" ]]; then
        echo "ERROR: No libftd2xx dylib was found in the FTDI DMG or its installer package." >&2
        exit 1
    fi

    mkdir -p "$(dirname "$FTDI_STAGED_LIBRARY")"
    cp -L "$FTDI_SOURCE_LIBRARY" "$FTDI_STAGED_LIBRARY"
else
    if [[ ! -f "$FTDI_SOURCE_LIBRARY" ]]; then
        echo "ERROR: FTDI D2XX library not found: $FTDI_SOURCE_LIBRARY" >&2
        exit 1
    fi
    mkdir -p "$(dirname "$FTDI_STAGED_LIBRARY")"
    if [[ "$FTDI_SOURCE_LIBRARY" -ef "$FTDI_STAGED_LIBRARY" ]]; then
        :
    else
        cp -L "$FTDI_SOURCE_LIBRARY" "$FTDI_STAGED_LIBRARY"
    fi
fi

if [[ ! -f "$FTDI_STAGED_LIBRARY" ]]; then
    echo "ERROR: FTDI D2XX library was not staged: $FTDI_STAGED_LIBRARY" >&2
    exit 1
fi

if [[ -z "$FTDI_ARCHITECTURES" ]]; then
    FTDI_ARCHITECTURES="$(uname -m)"
fi
IFS=';' read -r -a ARCH_ARRAY <<< "$FTDI_ARCHITECTURES"
if ! lipo "$FTDI_STAGED_LIBRARY" -verify_arch "${ARCH_ARRAY[@]}" >/dev/null 2>&1; then
    echo "ERROR: FTDI D2XX library does not contain architecture(s): $FTDI_ARCHITECTURES" >&2
    lipo -info "$FTDI_STAGED_LIBRARY" >&2 || true
    exit 1
fi

install_name_tool -id '@rpath/libftd2xx.dylib' "$FTDI_STAGED_LIBRARY"
codesign --force --sign - "$FTDI_STAGED_LIBRARY"
