@REM  Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
@REM  SPDX-License-Identifier: BSD-3-Clause-Clear

DEL /F /Q /S TACDev.egg-info > NUL
RMDIR /Q /S TACDev.egg-info

DEL /F /Q /S build > NUL
RMDIR /Q /S build

DEL /F /Q /S dist > NUL
RMDIR /Q /S dist

pip uninstall -y tacdev

@REM setuptools is not guaranteed to be present (e.g. the Microsoft Store
@REM build of Python does not ship it), and setup.py below imports it
@REM unconditionally. Install it first if missing rather than failing with
@REM "ModuleNotFoundError: No module named 'setuptools'".
python -c "import setuptools" 2>NUL || python -m pip install --user setuptools

@REM Use --user so this installs into the current user's own site-packages.
@REM Store/WindowsApps Python installs are read-only for their own
@REM site-packages (even when running elevated), so a plain
@REM "python setup.py install" fails with "Access is denied" there.

@REM If the installed product provides TACDev.dll
set "TACDEV_PRODUCT_DLL="
if exist "C:\Program Files\Qualcomm\Alpaca\TACDev.dll" set "TACDEV_PRODUCT_DLL=C:\Program Files\Qualcomm\Alpaca\TACDev.dll"
if not defined TACDEV_PRODUCT_DLL if exist "C:\Program Files\Qualcomm\QTAC\TACDev.dll" set "TACDEV_PRODUCT_DLL=C:\Program Files\Qualcomm\QTAC\TACDev.dll"
if defined TACDEV_PRODUCT_DLL goto installed_product
echo TACDev.dll not found in "C:\Program Files\Qualcomm\Alpaca" or "C:\Program Files\Qualcomm\QTAC": installing TACDev in editable mode for the local build.
python -m pip install --user -e "%~dp0."
goto :eof

:installed_product
echo Found "%TACDEV_PRODUCT_DLL%": installing TACDev into site-packages.
pushd "%~dp0"
python setup.py install --user
popd
