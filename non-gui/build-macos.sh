#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CONFIGURATION="${1:-Release}"

case "$CONFIGURATION" in
    Debug|Release)
        ;;
    -h|--help|help)
        echo "Usage: $0 [Debug|Release]"
        echo "Set FTD2XX_LIBRARY to use an existing macOS FTDI D2XX dylib."
        exit 0
        ;;
    *)
        echo "ERROR: Unsupported build configuration: $CONFIGURATION" >&2
        echo "Usage: $0 [Debug|Release]" >&2
        exit 2
        ;;
esac

MACOS_ARCH="${MACOS_ARCH:-$(uname -m)}"
case "$MACOS_ARCH" in
    arm64)
        BUILD_ARCH="ARM64"
        ;;
    x86_64)
        BUILD_ARCH="x64"
        ;;
    *)
        echo "ERROR: Unsupported macOS architecture '$MACOS_ARCH' (expected arm64 or x86_64)." >&2
        exit 1
        ;;
esac

for tool in cmake ninja; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: Required tool '$tool' was not found in PATH." >&2
        exit 1
    fi
done

OUTPUT_DIR="$SCRIPT_DIR/__Builds/MacOS/$BUILD_ARCH/$CONFIGURATION"
BUILD_DIR="$SCRIPT_DIR/build/macos-$MACOS_ARCH-$(printf '%s' "$CONFIGURATION" | tr '[:upper:]' '[:lower:]')-ninja"

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE="$CONFIGURATION" \
    -DCMAKE_OSX_ARCHITECTURES="$MACOS_ARCH"

cmake --build "$BUILD_DIR" --parallel

if [[ ! -f "$OUTPUT_DIR/lib/libTACDev.dylib" ]]; then
    echo "ERROR: Build completed but $OUTPUT_DIR/lib/libTACDev.dylib was not produced." >&2
    exit 1
fi

echo "Build complete: $OUTPUT_DIR"
