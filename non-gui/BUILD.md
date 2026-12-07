# Build Guide — non-gui/ (Qt-free subtree)

This subtree has **no Qt dependency**. It produces:

| Target | Type | Description |
|--------|------|-------------|
| `qtac-core` | static lib | Qt-free device communication core |
| `TACDev` | shared lib (DLL/SO) | C API wrapper over qtac-core |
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

---

## FTDI Bootstrap (automatic)

The FTDI `ftd2xx` library is downloaded and extracted automatically during
`cmake` configure. On first configure, CMake fetches the CDM driver archive
and places `ftd2xx.lib` / `ftd2xx.dll` under `__Builds\x64\` (Windows) or
`__Builds\Linux\` (Linux).

If your machine has no internet access, manually place the archive at
`third-party\CDM-v2.12.36.4-WHQL-Certified.zip` before running cmake.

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
