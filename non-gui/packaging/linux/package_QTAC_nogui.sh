#!/usr/bin/env bash

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

set -euo pipefail

PKG_NAME="${PKG_NAME:-qualcomm-qtac-nogui}"
VERSION="${VERSION:-1.0.0}"
ARCH="${ARCH:-linux-anycpu}"
MAINTAINER="${MAINTAINER:-Maintainer <maintainer@example.com>}"
DESCRIPTION="${DESCRIPTION:-Qualcomm QTAC TACDev SDK (Qt-free)}"
INSTALL_PREFIX="${INSTALL_PREFIX:-/opt/qcom/QTAC-nogui}"
CONFIG_INSTALL_DIR="/var/lib/qcom/data/QTAC"

case "${1:-}" in
  -v|--version|version)
    echo "$PKG_NAME $VERSION"
    exit 0
    ;;
esac

BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Source directories
SRC_DIR="$(realpath "$BASE_DIR/../../__Builds/Linux/Release")"
CONFIG_SRC_DIR="$(realpath "$BASE_DIR/../../../configurations")"
INTERFACES_SRC_DIR="$(realpath "$BASE_DIR/../../../interfaces")"
UDEV_RULES_SRC_DIR="$(realpath "$BASE_DIR/../../../udev-rules")"

OUTPUT_DIR="${OUTPUT_DIR:-$BASE_DIR/build}"

DEB_ARCH="$ARCH"
case "$(echo "$ARCH" | tr '[:upper:]' '[:lower:]')" in
  linux-anycpu|anycpu|any|noarch|all)
    DEB_ARCH="all"
    ;;
  x86_64|x64|amd64)
    DEB_ARCH="amd64"
    ;;
  aarch64|arm64)
    DEB_ARCH="arm64"
    ;;
  armhf)
    DEB_ARCH="armhf"
    ;;
  i386|x86)
    DEB_ARCH="i386"
    ;;
esac

if ! command -v dpkg-deb >/dev/null 2>&1; then
    echo "ERROR: dpkg-deb not found. Install dpkg-dev: sudo apt-get install dpkg-dev" >&2
    exit 1
fi

missing=0

for d in bin lib; do
    if [ ! -d "$SRC_DIR/$d" ]; then
        echo "ERROR: Missing source directory: $SRC_DIR/$d" >&2
        missing=1
    elif [ -z "$(ls -A "$SRC_DIR/$d")" ]; then
        echo "ERROR: Source directory empty: $SRC_DIR/$d" >&2
        missing=1
    fi
done

if [ ! -d "$CONFIG_SRC_DIR" ]; then
    echo "ERROR: Missing configurations directory: $CONFIG_SRC_DIR" >&2
    missing=1
fi

if [ ! -d "$INTERFACES_SRC_DIR" ]; then
    echo "ERROR: Missing interfaces directory: $INTERFACES_SRC_DIR" >&2
    missing=1
fi

if [ ! -d "$UDEV_RULES_SRC_DIR" ]; then
    echo "ERROR: Missing udev-rules directory: $UDEV_RULES_SRC_DIR" >&2
    missing=1
fi

if [ "$missing" -ne 0 ]; then
    exit 1
fi

WORKDIR="$(mktemp -d -t "${PKG_NAME}-build-XXXXXX")"
BUILDROOT="$WORKDIR/${PKG_NAME}_${VERSION}"

trap 'if [ "${NO_CLEANUP:-0}" -ne 1 ]; then rm -rf "$WORKDIR"; fi' EXIT

mkdir -p "$BUILDROOT/DEBIAN"
mkdir -p "$BUILDROOT$INSTALL_PREFIX/bin"
mkdir -p "$BUILDROOT$INSTALL_PREFIX/lib"
mkdir -p "$BUILDROOT$INSTALL_PREFIX/utils"
mkdir -p "$BUILDROOT$CONFIG_INSTALL_DIR/configurations"
mkdir -p "$BUILDROOT$CONFIG_INSTALL_DIR/interfaces"
mkdir -p "$OUTPUT_DIR"

chmod 0755 "$BUILDROOT/DEBIAN"

echo "Copying bin..."
cp -a "$SRC_DIR/bin/." "$BUILDROOT$INSTALL_PREFIX/bin/"

echo "Copying lib..."
cp -a "$SRC_DIR/lib/." "$BUILDROOT$INSTALL_PREFIX/lib/"

echo "Copying configurations..."
cp -a "$CONFIG_SRC_DIR/." \
      "$BUILDROOT$CONFIG_INSTALL_DIR/configurations/"

echo "Copying interfaces..."

if [ -d "$INTERFACES_SRC_DIR/C++/TACDev" ]; then
    mkdir -p "$BUILDROOT$CONFIG_INSTALL_DIR/interfaces/C++/TACDev"
    if ls "$INTERFACES_SRC_DIR/C++/TACDev/"*.h >/dev/null 2>&1; then
        cp -a "$INTERFACES_SRC_DIR/C++/TACDev/"*.h \
              "$BUILDROOT$CONFIG_INSTALL_DIR/interfaces/C++/TACDev/"
    else
        echo "WARNING: No C++ headers found in $INTERFACES_SRC_DIR/C++/TACDev" >&2
    fi
else
    echo "WARNING: Missing interfaces/C++/TACDev; C++ headers will be absent." >&2
fi

echo "Copying udev rules..."
cp -a "$UDEV_RULES_SRC_DIR/." \
      "$BUILDROOT$INSTALL_PREFIX/utils/"

find "$BUILDROOT$INSTALL_PREFIX/bin" -type f -exec chmod 755 {} \;
find "$BUILDROOT$INSTALL_PREFIX/lib" -type f -exec chmod 755 {} \;
find "$BUILDROOT$CONFIG_INSTALL_DIR/configurations" -type f -exec chmod 644 {} \; || true
find "$BUILDROOT$CONFIG_INSTALL_DIR/interfaces" -type f -exec chmod 644 {} \; || true

###############################################################################
# Fix RUNPATH for deployed binaries
###############################################################################

if command -v patchelf >/dev/null 2>&1; then

    echo "Fixing RUNPATH..."

    find "$BUILDROOT$INSTALL_PREFIX/bin" \
        -type f \
        -executable | while read -r exe
    do
        echo "Patching: $exe"
        patchelf \
            --set-rpath '$ORIGIN/../lib' \
            "$exe"
    done

else

    echo "WARNING: patchelf not found."
    echo "Install it using: sudo apt install patchelf"

fi

chown -R root:root "$BUILDROOT" 2>/dev/null || true

cat > "$BUILDROOT/DEBIAN/control" <<EOF
Package: $PKG_NAME
Version: $VERSION
Section: utils
Priority: optional
Architecture: $DEB_ARCH
Maintainer: $MAINTAINER
Depends: bash, coreutils, libudev1
Description: $DESCRIPTION
EOF

chmod 0644 "$BUILDROOT/DEBIAN/control"

cat > "$BUILDROOT/DEBIAN/postinst" <<EOF
#!/usr/bin/env bash
set -e

INSTALL_PREFIX="$INSTALL_PREFIX"
CONFIG_DIR="$CONFIG_INSTALL_DIR/configurations"
LOG_FILE="\$INSTALL_PREFIX/qtac_install.log"

export LD_LIBRARY_PATH="\$INSTALL_PREFIX/lib:\${LD_LIBRARY_PATH:-}"

mkdir -p "\$INSTALL_PREFIX" || true

touch "\$LOG_FILE" || true
chmod 0644 "\$LOG_FILE" || true

echo "" >> "\$LOG_FILE"
echo "==============================================================" >> "\$LOG_FILE"
echo "[QTAC-nogui] Installation started: \$(date)" >> "\$LOG_FILE"
echo "==============================================================" >> "\$LOG_FILE"

chmod -R 0755 "\$INSTALL_PREFIX" || true
chmod -R 0755 "$CONFIG_INSTALL_DIR" || true

chown -R root:root "\$INSTALL_PREFIX" || true
chown -R root:root "$CONFIG_INSTALL_DIR" || true

echo "[QTAC-nogui] Executing update-device-list..." >> "\$LOG_FILE"

if [ -x "\$INSTALL_PREFIX/bin/update-device-list" ]; then

    if "\$INSTALL_PREFIX/bin/update-device-list" \
        dir="\$CONFIG_DIR" \
        >> "\$LOG_FILE" 2>&1
    then
        echo "[QTAC-nogui] update-device-list completed successfully." >> "\$LOG_FILE"
    else
        RET=\$?
        echo "[QTAC-nogui] WARNING: update-device-list failed with return code \$RET" >> "\$LOG_FILE"
    fi

else
    echo "[QTAC-nogui] ERROR: update-device-list not found or not executable." >> "\$LOG_FILE"
fi

echo "[QTAC-nogui] Installing udev rules..." >> "\$LOG_FILE"

if [ -f "\$INSTALL_PREFIX/utils/99-QTAC-USB.rules" ]; then

    cp "\$INSTALL_PREFIX/utils/99-QTAC-USB.rules" \
       /etc/udev/rules.d/

    udevadm control --reload

    echo "[QTAC-nogui] udev rules installed successfully." >> "\$LOG_FILE"

else
    echo "[QTAC-nogui] ERROR: 99-QTAC-USB.rules not found." >> "\$LOG_FILE"
fi

echo "[QTAC-nogui] Installation complete." >> "\$LOG_FILE"

exit 0
EOF

chmod 0755 "$BUILDROOT/DEBIAN/postinst"

cat > "$BUILDROOT/DEBIAN/prerm" <<'EOF'
#!/usr/bin/env bash
set -e

LOG_FILE="/opt/qcom/QTAC-nogui/qtac_install.log"

if [ -f "$LOG_FILE" ]; then
    echo "" >> "$LOG_FILE" 2>&1
    echo "==============================================================" >> "$LOG_FILE" 2>&1
    echo "[QTAC-nogui] Uninstall started: $(date)" >> "$LOG_FILE" 2>&1
    echo "==============================================================" >> "$LOG_FILE" 2>&1
fi

exit 0
EOF

chmod 0755 "$BUILDROOT/DEBIAN/prerm"

cat > "$BUILDROOT/DEBIAN/postrm" <<'EOF'
#!/usr/bin/env bash
set -e

LOG_FILE="/opt/qcom/QTAC-nogui/qtac_install.log"

rm -f "$LOG_FILE"

rm -f /etc/udev/rules.d/99-QTAC-USB.rules

udevadm control --reload 2>/dev/null || true

rmdir /opt/qcom/QTAC-nogui 2>/dev/null || true

# Remove shared config dir only if empty (GUI package may own it too)
rmdir /var/lib/qcom/data/QTAC 2>/dev/null || true
rmdir /var/lib/qcom/data 2>/dev/null || true

exit 0
EOF

chmod 0755 "$BUILDROOT/DEBIAN/postrm"

OUTPUT_DEB="$OUTPUT_DIR/${PKG_NAME}_${VERSION}_${ARCH}.deb"

echo "Building package -> $OUTPUT_DEB"

if dpkg-deb --help 2>&1 | grep -q -- '--root-owner-group'; then
    dpkg-deb --build --root-owner-group "$BUILDROOT" "$OUTPUT_DEB"
else
    dpkg-deb --build "$BUILDROOT" "$OUTPUT_DEB"
fi

echo "Successfully built: $OUTPUT_DEB"

###############################################################################
# Verify Generated Package Contents
###############################################################################

echo ""
echo "Verifying generated package contents..."

DEB_CONTENTS="$WORKDIR/deb-contents.txt"
dpkg-deb -c "$OUTPUT_DEB" > "$DEB_CONTENTS"

pkg_invalid=0

expected_paths=(
    "$INSTALL_PREFIX/bin/"
    "$INSTALL_PREFIX/lib/"
    "$CONFIG_INSTALL_DIR/configurations/"
    "$CONFIG_INSTALL_DIR/interfaces/C++/TACDev/"
)

for p in "${expected_paths[@]}"; do
    if grep -q -F " .$p" "$DEB_CONTENTS"; then
        echo "  OK    $p"
    else
        echo "  ERROR $p missing from $OUTPUT_DEB" >&2
        pkg_invalid=1
    fi
done

if [ "$pkg_invalid" -ne 0 ]; then
    echo ""
    echo "ERROR: Generated package is missing expected content." >&2
    echo "Full package listing:" >&2
    cat "$DEB_CONTENTS" >&2
    exit 1
fi

echo "Package content verification passed."
