@REM  Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
@REM  SPDX-License-Identifier: BSD-3-Clause-Clear

@echo off
setlocal EnableDelayedExpansion

@REM ---------------------------------------------------------------------------
@REM  Detect host architecture
@REM ---------------------------------------------------------------------------
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" (
    set ARCH=ARM64
    set VCVARS_ARCH_ARG=arm64
) else (
    set ARCH=x64
    set VCVARS_ARCH_ARG=amd64
)

echo Architecture        : %ARCH%

@REM ---------------------------------------------------------------------------
@REM  Locate and call VS2022 vcvarsall
@REM ---------------------------------------------------------------------------
set VCVARS_FOUND=0
set VS_INSTALL_DIR=

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "!VSWHERE!" (
    "!VSWHERE!" -nologo -latest -property installationPath > "%TEMP%\vs_path.txt" 2>nul
    set /p VS_INSTALL_DIR= < "%TEMP%\vs_path.txt"
    del "%TEMP%\vs_path.txt" 2>nul
)

if not "!VS_INSTALL_DIR!"=="" (
    if exist "!VS_INSTALL_DIR!\VC\Auxiliary\Build\vcvarsall.bat" (
        call "!VS_INSTALL_DIR!\VC\Auxiliary\Build\vcvarsall.bat" %VCVARS_ARCH_ARG%
        set VCVARS_FOUND=1
        echo VS2022 toolchain     : !VS_INSTALL_DIR! [OK]
        goto :vcvars_done
    )
)

for %%E in (Enterprise Community Professional) do (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat" %VCVARS_ARCH_ARG%
        set VCVARS_FOUND=1
        goto :vcvars_done
    )
)
set "BUILDTOOLS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
if exist "!BUILDTOOLS!" (
    call "!BUILDTOOLS!" %VCVARS_ARCH_ARG%
    set VCVARS_FOUND=1
    goto :vcvars_done
)

:vcvars_done
if "%VCVARS_FOUND%"=="0" (
    echo ERROR: Visual Studio 2022 %ARCH% build tools not found.
    exit /b 1
)

@REM ---------------------------------------------------------------------------
@REM  Build non-gui/
@REM ---------------------------------------------------------------------------
cmake -S non-gui -B build\non-gui -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build\non-gui -j4
if errorlevel 1 exit /b 1

echo BUILD_SUCCESS
