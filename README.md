# Qualcomm Test Automation Controller (QTAC)

[![CMake Build](https://github.com/qualcomm/qcom-test-automation-controller/actions/workflows/build.yml/badge.svg)](https://github.com/qualcomm/qcom-test-automation-controller/actions/workflows/build.yml)

## Table of Contents
- [Introduction](#introduction)
- [What You Get](#what-you-get)
- [Hardware Requirements](#hardware-requirements)
- [Common Prerequisites](#common-prerequisites)
- [Windows Guide](#windows-guide)
- [Linux Guide](#linux-guide)
- [macOS Guide](#macos-guide)
- [Installing QTAC](#installing-qtac)
- [Repository Structure](#repository-structure)
- [Application Dependency Architecture](#application-dependency-architecture)
- [Advanced Topics](#advanced-topics)
- [Support & Contributing](#support--contributing)

## Introduction

QTAC is a software suite that enables users to control Qualcomm devices remotely via a Qualcomm approved debug board connected to a host.

## What You Get

| Application | Description |
| :--- | :--- |
| **Test Automation Controller (TAC)** | Control Qualcomm devices remotely using UI |
| **TAC Configuration Editor** | Design configurable TAC UI based on GPIO use-cases |
| **Device Catalog** | Program debug board and view supported Qualcomm platforms |
| **Command-line utilities** | DevList, FTDICheck, LITEProgrammer, PSOCProgrammer, TACDump, UpdateDeviceList |

![QTAC UI Overview](./docs/resources/qtac-sw-suite.png)

## Hardware Requirements

**Required Hardware**:
- Qualcomm approved debug board (FTDI, Cypress PSoC5LP or Microchip PIC32CX SG41-based)
- Qualcomm device to be controlled
- USB Cables: Type B Micro-USB (Board to Host) & Type-C (Device to Host)

**Setup**: Connect the device to the debug board (directly or via cable strip) and both to the host.

> [!IMPORTANT]
> PSOC debug boards must be factory-programmed with firmware. If the board isn't recognized, it likely lacks programming.

![QTAC Hardware Software Setup](./docs/resources/qtac-setup-overview.drawio.png)

## Common Prerequisites

### Development Tools

| Category | Software | Minimum Version |
| :-- | :-- | :-- |
| **OS** | Windows / Linux / macOS | Windows 10+ / Ubuntu 22.04+ / macOS as supported by your Qt build ([Qt 6.8 platforms](https://doc.qt.io/qt-6.8/supported-platforms.html)) |
| **Compiler** | [MSVC 2022](https://aka.ms/vs/17/release/vs_community.exe) / GCC / Apple Clang | MSVC 2022 / GCC-11, G++-11, GLIBC-2.35 / Xcode Command Line Tools |
| **Build System** | [CMake](https://cmake.org/download/) | 3.24+ |
| **Build Tool** | [Ninja](https://ninja-build.org/) (via Qt installer, system package manager, or direct download) | 1.10+ |
| **UI Framework** | [Qt Open-source](https://www.qt.io/download-qt-installer-oss) | 6.8.0+ |

> [!NOTE]
> Review license terms for [Visual Studio](https://visualstudio.microsoft.com/license-terms/) and [Qt](https://www.qt.io/development/download-open-source). MSVC 2022 is linked as Qt does not yet support later MSVC versions.

### Drivers

- **[FTDI D2XX drivers](https://ftdichip.com/drivers/d2xx-drivers/)**: For debug board interaction.
- **[Qualcomm USB Drivers](https://softwarecenter.qualcomm.com/catalog/item/Qualcomm_Userspace_Driver)**: To view device status.

> [!NOTE]
> FTDI libraries are downloaded _automatically_ during the cmake configuration step when building from source.
> If the automatic download fails (e.g. due to network restrictions), download the archive manually and place it in the `third-party/` directory before re-running cmake:
>
> | Platform | Archive |
> | :-- | :-- |
> | **Windows x64** | [`CDM-v2.12.36.4-WHQL-Certified.zip`](https://web.archive.org/web/20250820134143/https://ftdichip.com/wp-content/uploads/2023/09/CDM-v2.12.36.4-WHQL-Certified.zip) |
> | **Windows ARM64** | [`CDM-v2.12.36.20-for-ARM64-WHQL-Certified.zip`](https://web.archive.org/web/20250821211500/https://ftdichip.com/wp-content/uploads/2025/03/CDM-v2.12.36.20-for-ARM64-WHQL-Certified.zip) |
> | **Linux x86_64** | [`libftd2xx-linux-x86_64-1.4.33.tgz`](https://web.archive.org/web/20250822044524/https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-x86_64-1.4.33.tgz) |
> | **Linux ARMv8** | [`libftd2xx-linux-arm-v8-1.4.33.tgz`](https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-arm-v8-1.4.33.tgz) |
> | **macOS** | [`D2XX1.4.30.dmg`](https://ftdichip.com/wp-content/uploads/2024/04/D2XX1.4.30.dmg) |

### Optional Software

QTAC allows you to view streaming device logs as you transition the device between different states. The debug logs are streamed over USB serial interface(s).

To view these logs, you may install [Putty](https://www.putty.org/) or similar terminal software. QTAC does not depend on or use this software.

### Clone Repository

```bash
git clone https://github.com/qualcomm/qcom-test-automation-controller.git
```

## Windows Guide

### Configuration

1. **Git**: Install [Git for Windows](https://git-scm.com/download/win).

2. **Visual Studio 2022**: Install the
   [Community](https://aka.ms/vs/17/release/vs_community.exe),
   Professional, or Enterprise edition and select the following workloads:
   - **Desktop development with C++** (required — provides MSVC compiler, CMake, and Ninja)
   - **.NET desktop development** (required for C# interop builds)

   ![Desktop development with C++](./docs/resources/qtac-msvc-2022-requirements.png)
   > [!NOTE]
   > CMake 3.24+ and Ninja are bundled with Visual Studio; no separate installation needed.

3. **Qt 6.8+**: Use the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss)
   and select the following for your target architecture:
   - Qt 6.8.x → **MSVC 2022 64-bit** (compiler binaries; x64 hosts)
   - Qt 6.8.x → **MSVC 2022 ARM64** (compiler binaries; ARM64 hosts)
   - Qt 6.8.x → **Qt Serial Port**
   - Qt 6.8.x → **Qt Multimedia**

   > [!NOTE]
   > Installation using Qt Online Installer requires a Qt account.

4. **Environment Variable** — set `QTBIN` permanently in your user environment:

   **x64**:
   ```cmd
   setx QTBIN C:\Qt\<version>\msvc2022_64\bin
   ```
   **ARM64**:
   ```cmd
   setx QTBIN C:\Qt\<version>\msvc2022_arm64\bin
   ```

   Open a new command prompt after running `setx` for the change to take effect.

### Build & Usage

Execute `build.bat` to generate executables. The build targets the host architecture automatically (x64 on an x64 host, ARM64 on an ARM64 host):

```cmd
build.bat
```

**Build options**:
| Flag | Description |
| :-- | :-- |
| `--pristine` | Delete `build\`, `__Builds\`, and cached downloads before building (default) |
| `--incremental` | Reuse existing build tree and downloaded libraries |
| `--no-gui` | Build only headless libraries (`QCommonConsole`, `TACDev`) without Qt GUI modules or applications |
| `--debug` | Also build a Debug configuration (Release is always built) |
| `--install` | Install binaries, libraries, headers, and configs to `CMAKE_INSTALL_PREFIX` (default: `C:\Program Files\QTAC`); requires Administrator |
| `--deploy` | Run `windeployqt` to bundle Qt DLLs into each app directory (slow; use for distribution packages) |

**Build output**:
- x64 Debug (with `--debug`): `__Builds\x64\Debug`
- x64 Release: `__Builds\x64\Release`
- ARM64 Debug (with `--debug`): `__Builds\ARM64\Debug`
- ARM64 Release: `__Builds\ARM64\Release`

**Usage**:
```cmd
__Builds\x64\Release\QTAC.exe
__Builds\ARM64\Release\QTAC.exe
```

## Linux Guide

### Configuration

> [!IMPORTANT]
> - Installation using Qt Online Installer will require users to create a Qt account.
> - If you're frequently working with Qt on Linux, consider adding the environment variables to `.bashrc`.

1. **Build Tools**:
   ```bash
   sudo apt install cmake build-essential ninja-build git libudev-dev uuid-dev libgl1-mesa-dev libfontconfig1 libfreetype6
   ```
   - `cmake` 3.24 or later
   - `build-essential` — GCC/G++ 11 or later and make
   - `ninja-build` — faster parallel builds (recommended)

   `libudev-dev` is required by `hidapi` (used for Arduino BugHopper V2 HID support); `uuid-dev` is required to link QTAC and the configuration editor; `libfontconfig1` and `libfreetype6` are required by Qt GUI (preinstalled on Ubuntu desktop).

   Ubuntu 22.04's `apt` package is CMake 3.22, which is too old; install a newer one, for example:
   ```bash
   pip install --user "cmake>=3.24,<4"
   ```

2. **Qt 6.8+** (choose one):

   **Option A**: System Qt via apt (Debian 13+ / Ubuntu 25.04+)
   ```bash
   sudo apt install qt6-base-dev qt6-multimedia-dev qt6-serialport-dev qt6-tools-dev
   ```
   > [!NOTE]
   > Ubuntu 24.04 ships Qt 6.4 and Ubuntu 22.04 ships Qt 6.2, both below the 6.8
   > minimum. Use Option B or C on those releases.

   For `--no-gui` builds only `QCommonConsole` and `TACDev` are compiled, so fewer Qt
   packages are needed:
   ```bash
   sudo apt install qt6-base-dev qt6-serialport-dev qt6-tools-dev
   ```

   **Option B**: Qt Online Installer (any distro / Ubuntu version)
   - Install Qt 6.8+ for **GCC 64-bit**, selecting the **Qt Serial Port** and
     **Qt Multimedia** components using the
     [Qt Online Installer](https://www.qt.io/download-qt-installer-oss)

   **Option C**: aqtinstall (scriptable, no Qt account required)
   ```bash
   pip install aqtinstall
   aqt install-qt linux desktop 6.8.0 gcc_64 -m qtserialport qtmultimedia
   ```

3. **USB Access** — install the udev rule so the debug board is accessible without root:
   ```bash
   sudo cp udev-rules/99-QTAC-USB.rules /etc/udev/rules.d/
   sudo udevadm control --reload
   sudo udevadm trigger
   ```

4. **Environment Variable** — set `QTBIN` to the Qt `bin/` directory:

   System Qt (apt):
   ```bash
   export QTBIN=/usr/lib/qt6/bin
   ```
   Qt Online Installer or aqtinstall:
   ```bash
   export QTBIN=~/Qt/6.8.0/gcc_64/bin
   ```

### Build & Usage

Execute `build.sh` to generate executables:

```bash
./build.sh
```

**Build options**:
| Flag | Description |
| :-- | :-- |
| `--pristine` | Delete `build/`, `__Builds/`, and cached downloads before building (default) |
| `--incremental` | Reuse the existing build tree; skip the clean step. |
| `--no-gui` | Build only headless libraries (`QCommonConsole`, `TACDev`) without Qt GUI modules or applications; omits Qt Multimedia, Widgets, `qcommon`, `ui-common`, and all GUI apps |
| `--debug` | Also build a Debug configuration (Release is always built). |
| `--install` | Install binaries, libraries, headers, and configs to `CMAKE_INSTALL_PREFIX` (default: `/usr/local`); invokes `sudo cmake --install` |
| `--deploy` | Bundle the Qt runtime for distribution. On Linux, copies Qt libraries, plugins, and ICU/FFmpeg into `__Builds/Linux-<distro>/Release`; this requires a relocatable Qt (Qt Online Installer or aqtinstall), since a distribution Qt keeps its libraries in the shared system library directory and cannot be bundled. On macOS, `macdeployqt` runs from the CMake install script, so combine it with `--install`. Slow; omit it to run against the system Qt. |

**No-GUI build** — omits Qt Multimedia, Qt Widgets, `qcommon`, `ui-common`, and all GUI
applications. Only `QCommonConsole` and `TACDev` are compiled:

```bash
./build.sh --no-gui
```

**Build output**:
- Release: `__Builds/Linux-<distro>/Release`
- Debug (with `--debug`): `__Builds/Linux-<distro>/Debug`

**Usage**:
```bash
./__Builds/Linux-$(. /etc/os-release && echo "$ID")/Release/bin/TAC
```

## macOS Guide

### Configuration

1. **Xcode Command Line Tools**:
   ```bash
   xcode-select --install
   ```

2. **CMake 3.24+** (choose one):
   - Download from [cmake.org](https://cmake.org/download/)
   - Or install via Homebrew: `brew install cmake`

3. **Qt 6.8+** (choose one):

   **Option A**: Homebrew (simplest — includes all required modules)
   ```bash
   brew install qt
   ```

   **Option B**: Qt Online Installer
   - Use the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss) and select
     the following for the **macOS** target:
     - Qt 6.8.x → **macOS** (compiler binaries)
     - Qt 6.8.x → **Qt Serial Port**
     - Qt 6.8.x → **Qt Multimedia**

   > [!NOTE]
   > Installation using Qt Online Installer requires a Qt account.

4. **Environment Variable** — set `QTBIN` to the Qt `bin/` directory:

   Homebrew:
   ```bash
   export QTBIN=$(brew --prefix qt)/bin
   ```
   Qt Online Installer:
   ```bash
   export QTBIN=~/Qt/6.8.0/macos/bin
   ```

### Build & Usage

`build.sh` is used on macOS with the same flags as Linux. FTDI D2XX is downloaded
automatically from an FTDI-provided DMG at cmake configure time (requires `hdiutil`,
which is built into macOS).

```bash
./build.sh
```

**Build output**:
- Release: `__Builds/macOS/Release`
- Debug (with `--debug`): `__Builds/macOS/Debug`

**Usage**:
```bash
open __Builds/macOS/Release/bin/TAC.app
```

## Installing QTAC

Pass `--install` to `build.sh` or `build.bat` to run `cmake --install` after a successful
build. The default install prefix is `/usr/local` on Linux/macOS and
`C:\Program Files\QTAC` on Windows. Override it by setting `CMAKE_INSTALL_PREFIX` in your
cmake invocation.

### Linux

```bash
./build.sh --install
# or, to install to a custom prefix:
cmake --install build/debian/Release --prefix /opt/qtac
```

| Installed path | Content |
| :-- | :-- |
| `$PREFIX/bin/TAC` | Test Automation Controller GUI |
| `$PREFIX/bin/TACConfigEditor` | TAC Configuration Editor GUI |
| `$PREFIX/bin/DeviceCatalog` | Device Catalog GUI |
| `$PREFIX/bin/DevList` | List connected debug boards |
| `$PREFIX/bin/TACDump` | Dump TAC configuration |
| `$PREFIX/bin/FTDICheck` | FTDI device diagnostics |
| `$PREFIX/bin/UpdateDeviceList` | Update the device list |
| `$PREFIX/bin/LITEProgrammer` | Program LITE debug boards |
| `$PREFIX/bin/qt.conf` | Qt plugin path for installed binaries |
| `$PREFIX/lib/libTACDev.a` | TACDev C++ static library |
| `$PREFIX/lib/libftd2xx.a` | FTDI D2XX static library |
| `$PREFIX/include/qtac/TACDev.h` | TACDev public header |
| `$PREFIX/share/qtac/configurations/` | Device configuration files (`.tcnf`, `devicelist.json`) |
| `$PREFIX/share/applications/` | `.desktop` files for TAC, TACConfigEditor, DeviceCatalog |
| `$PREFIX/share/icons/` | Application icons |

Installed binaries have RPATH `$ORIGIN:$ORIGIN/../lib` so they find `libftd2xx.a` at
runtime without needing `LD_LIBRARY_PATH`.

### Windows

Run `build.bat --install` from an **Administrator** command prompt. The install step
checks for Administrator privileges and exits if not elevated.

| Installed path | Content |
| :-- | :-- |
| `$PREFIX\bin\TAC.exe` | Test Automation Controller GUI |
| `$PREFIX\bin\TACConfigEditor.exe` | TAC Configuration Editor GUI |
| `$PREFIX\bin\DeviceCatalog.exe` | Device Catalog GUI |
| `$PREFIX\bin\DevList.exe` | List connected debug boards |
| `$PREFIX\bin\TACDump.exe` | Dump TAC configuration |
| `$PREFIX\bin\FTDICheck.exe` | FTDI device diagnostics |
| `$PREFIX\bin\UpdateDeviceList.exe` | Update the device list |
| `$PREFIX\bin\LITEProgrammer.exe` | Program LITE debug boards |
| `$PREFIX\lib\TACDev.lib` | TACDev C++ static library (Release) |
| `$PREFIX\lib\ftd2xx.lib` | FTDI D2XX static library |
| `$PREFIX\include\qtac\TACDev.h` | TACDev public header |
| `$PREFIX\share\qtac\configurations\` | Device configuration files |

> [!NOTE]
> Qt DLLs are **not** bundled unless `--deploy` was also passed. Without `--deploy`,
> ensure Qt's `bin\` directory is on `PATH` when running installed binaries.

### macOS

```bash
./build.sh --install
# or, to install to a custom prefix:
sudo cmake --install build/macOS/Release --prefix /opt/qtac
```

| Installed path | Content |
| :-- | :-- |
| `$PREFIX/bin/TAC.app` | Test Automation Controller GUI (app bundle) |
| `$PREFIX/bin/TACConfigEditor.app` | TAC Configuration Editor GUI (app bundle) |
| `$PREFIX/bin/DeviceCatalog.app` | Device Catalog GUI (app bundle) |
| `$PREFIX/bin/DevList` | List connected debug boards |
| `$PREFIX/bin/TACDump` | Dump TAC configuration |
| `$PREFIX/bin/FTDICheck` | FTDI device diagnostics |
| `$PREFIX/bin/UpdateDeviceList` | Update the device list |
| `$PREFIX/bin/LITEProgrammer` | Program LITE debug boards |
| `$PREFIX/lib/libTACDev.a` | TACDev C++ static library |
| `$PREFIX/lib/libftd2xx.a` | FTDI D2XX static library |
| `$PREFIX/include/qtac/TACDev.h` | TACDev public header |
| `$PREFIX/share/qtac/configurations/` | Device configuration files |

App bundles embed an RPATH pointing to the Qt frameworks directory used at build time.
Pass `--deploy --install` to run `macdeployqt` from the install step and make the installed
bundles fully self-contained for distribution.

## Repository Structure

| Directory | Content |
| :-- | :-- |
| `.github` | CI/CD build pipelines |
| `configurations` | Platform-specific pin configurations |
| `docs` | Documentation and guides |
| `examples` | Device-control automation scripts |
| `interfaces` | APIs for C++, Python, C#, and Java |
| `src` | Source files (Applications & Libraries) |
| `third-party` | External dependency scripts |

## Application Dependency Architecture

![App dependency](./docs/resources/app-dependency.drawio.png)

## Advanced Topics

- [Build Using Qt Creator](./docs/getting-started/02-Build-Using-Qt-Creator.md)
- [Python API Guide](./docs/bootcamp/01-Bootcamp.md)

## Support & Contributing

- **Security**: Review [SECURITY.md](./.github/SECURITY.md) for vulnerability reporting.
- **Contributing**: Review [License](./LICENSE) and [Code of Conduct](./CODE-OF-CONDUCT.md).
