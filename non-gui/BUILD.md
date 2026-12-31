# Build Guide — non-gui/ (Qt-free subtree)

This subtree has **no Qt dependency**. It produces:

| Target | Type | Description |
|--------|------|-------------|
| `qtac-core` | static lib | Qt-free device communication core |
| `TACDev` | shared lib (DLL/SO/dylib) | C API wrapper over qtac-core |
| `taccl` | executable | Qt-free CLI for TACDev |
| `FTDICheck` | executable (Windows only) | FTDI driver validation tool |
| Test executables | executables | Unit and integration tests |

---

## Prerequisites (Windows)

| Tool | Version | Notes |
|------|---------|-------|
| Visual Studio Build Tools | 2022 | MSVC x64 toolchain (`cl.exe`) |
| CMake | 3.22+ | Must be on `PATH` |
| Ninja | any | Must be on `PATH` |
| FTDI CDM driver SDK | 2.12.36+ | Auto-bootstrapped at configure time |

## Prerequisites (Linux)

| Tool | Version | Notes |
|------|---------|-------|
| GCC | 7+ | C++11 support required |
| CMake | 3.22+ | Must be on `PATH` |
| Ninja | any | Install via `sudo apt install ninja-build` |
| libudev-dev | any | `sudo apt install libudev-dev` (required for hidapi) |

## Prerequisites (macOS)

| Tool | Version | Notes |
|------|---------|-------|
| Xcode Command Line Tools | current | Provides Clang and Apple system frameworks |
| CMake | 3.22+ | Must be on `PATH` |
| Ninja | any | Must be on `PATH` |
| FTDI D2XX driver | 1.4.30 | Downloaded and extracted automatically during CMake configure; `curl`, `hdiutil`, `lipo`, and `install_name_tool` are required |

---

## Build (Windows)

```powershell
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"

cmake -S non-gui -B build/non-gui -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/non-gui
```

Outputs land in `non-gui/__Builds/x64/Release/bin/` and `lib/`.

## Build (Linux)

```bash
cmake -S non-gui -B build/non-gui -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/non-gui
```

Outputs land in `non-gui/__Builds/Linux/Release/bin/` and `lib/`.

## Build (macOS)

The non-GUI build does not require Qt. During configure, CMake invokes
`non-gui/bootstrap-macos-ftdi.sh` to download the FTDI D2XX 1.4.30 DMG to
`third-party/D2XX1.4.30.dmg`, mount it, and stage the `libftd2xx` library. Run:

```bash
./non-gui/build-macos.sh Release
```

Set `MACOS_ARCH=arm64` or `MACOS_ARCH=x86_64` to select a target architecture.
The downloaded DMG is reused on later builds. To use an existing dylib instead,
set `FTD2XX_LIBRARY=/path/to/libftd2xx.dylib`. The build stages a normalized
copy under `non-gui/__Builds/MacOS/<architecture>/<configuration>/lib/`.

---

## FTDI Bootstrap (automatic)

The FTDI `ftd2xx` library is bootstrapped automatically during CMake configure.
Windows and Linux fetch and extract their archives. macOS calls
`bootstrap-macos-ftdi.sh` to download and mount `D2XX1.4.30.dmg` and stage the
D2XX dylib. The macOS DMG is cached at
`third-party/D2XX1.4.30.dmg`; Windows and Linux archives are cached under
`third-party/` as well.

For offline macOS builds, place a valid FTDI D2XX 1.4.30 DMG at
`third-party/D2XX1.4.30.dmg`, or set `FTD2XX_LIBRARY` to an existing dylib.

---

## Project Structure

```
non-gui/
├── CMakeLists.txt              entry point (no Qt)
├── library/                    qtac-core Qt-free static lib
├── tacdev/                     TACDev shared lib (C API)
├── test/                       unit + integration tests
└── tools/
    ├── taccl/                  Qt-free CLI tool
    ├── update-device-list/     devicelist.json generator
    └── ftdi-check/             FTDI driver validation (Windows)
```

---

## Running Tests

### Non-hardware tests (no device required)

```bash
# Linux
cd build/non-gui
./test_bytearray
./test_coders_commands
./test_containers
./test_platform_configs
./test_signal
./test_string
./test_stringutils
```

```bat
rem Windows
cd build\non-gui
test_bytearray.exe
test_coders_commands.exe
test_containers.exe
test_platform_configs.exe
test_signal.exe
test_string.exe
test_stringutils.exe
```

### Hardware integration tests (device must be connected)

```bash
./test_hardware_ftdi    # requires a TACLite (FTDI) device
./test_hardware_psoc    # requires a PSoC TAC device
./test_tacdev_api       # requires any supported TAC device
```

---

## TACDev.dll — Consumer Files

| File | Location after build |
|------|---------------------|
| `TACDev.dll` | `non-gui/__Builds/x64/Release/bin/TACDev.dll` |
| `libTACDev.dylib` | `non-gui/__Builds/MacOS/<architecture>/Release/lib/libTACDev.dylib` |
| `TACDev.lib` | `non-gui/__Builds/x64/Release/lib/TACDev.lib` |
| `TACDev.h` | `non-gui/tacdev/TACDev.h` |
| `ftd2xx.dll` | copy from `__Builds/x64/Release/bin/` |
| `devicelist.json` | `configurations/devicelist.json` |
| `*.tcnf` | `configurations/*.tcnf` |

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---------|-------------|-----|
| `ftd2xx.lib not found` | Bootstrap failed or no internet | Pre-place archive at `third-party/CDM-v2.12.36.4-WHQL-Certified.zip` |
| `cl.exe` not found | MSVC env not loaded | Run `vcvars64.bat` first |
| `libudev not found` | Missing dev headers | `sudo apt install libudev-dev` |
| hidapi not found | FetchContent network issue | Ensure internet access during first configure |
| Permission denied on device (Linux) | Missing udev rules | Copy rules from `udev-rules/` to `/etc/udev/rules.d/` |
