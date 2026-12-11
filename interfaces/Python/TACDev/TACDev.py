# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
# Don't modify this file or copy it's contents to directories.
# If you do, you run the risk of missing out on bug fixes and product updates.
import logging
import os
import platform
import struct
import time
from ctypes import *
from pathlib import Path
from sys import exit

# Configure logging.
# Do not call logging.basicConfig() here: it configures the root logger of the
# host application at import time. Give this module's logger its own handler
# instead, so messages are still shown when the host has not set up logging.
# Hosts can adjust or replace it via logging.getLogger(<this module name>).
logger = logging.getLogger(__name__)
if logger.level == logging.NOTSET:
    logger.setLevel(logging.INFO)
if not logger.handlers:
    _log_handler = logging.StreamHandler()
    _log_handler.setFormatter(logging.Formatter(logging.BASIC_FORMAT))
    logger.addHandler(_log_handler)
    logger.propagate = False

# Installed product locations searched before the local development build.
_INSTALL_DIRS = {
    "win32": [
        Path(r"C:\Program Files\Qualcomm\Alpaca"),
        Path(r"C:\Program Files\Qualcomm\QTAC"),
    ],
    "linux": [
        Path("/opt/qcom/Alpaca/lib"),
        Path("/opt/qcom/QTAC/lib"),
    ],
}

_LIB_NAMES = {
    "win32": "TACDev.dll",
    "linux": "libTACDev.so",
}

def _distro_id() -> str:
    """ID= from /etc/os-release, or "" when it cannot be read."""
    try:
        with open("/etc/os-release", encoding="utf-8") as f:
            for line in f:
                key, _, value = line.partition("=")
                if key == "ID":
                    return value.strip().strip('"\'')
    except OSError:
        pass
    return ""


# Relative paths of a local development build, tried in order. The Linux build
# tree is qualified by distro ID (see the Common.cmake files) so that builds for
# different distributions can coexist, which means the directory name depends on
# where the build ran. The unqualified path is kept as a fallback for trees
# configured by calling cmake directly without -DLINUX_DISTRO.
_LINUX_DEV_LIBS = []
if _distro_id():
    _LINUX_DEV_LIBS.append(
        Path(f"__Builds/Linux-{_distro_id()}/Release/lib/libTACDev.so")
    )
_LINUX_DEV_LIBS.append(Path("__Builds/Linux/Release/lib/libTACDev.so"))

_LIBS = {
    ("win32",  "AMD64"): [Path("__Builds/x64/Release/bin/TACDev.dll")],
    ("win32",  "ARM64"): [Path("__Builds/ARM64/Release/bin/TACDev.dll")],
    ("linux",  "x86_64"): _LINUX_DEV_LIBS,
}

_THIS_FILE_PARENTS = Path(__file__).resolve().parents
_DEV_ROOTS = [_THIS_FILE_PARENTS[3]] if len(_THIS_FILE_PARENTS) > 3 else []
_DEV_ROOTS.append(Path.cwd())


def _find_lib() -> Path:
    os_key  = "win32" if platform.system() == "Windows" else "linux"
    machine = platform.machine()

    rels = _LIBS.get((os_key, machine))
    if rels is None:
        logger.error(
            f"Unsupported platform: {platform.system()} {machine}.\n"
            "  QTAC supports Windows x64, Windows ARM64, and Linux x86_64."
        )
        exit(1)

    if struct.calcsize("P") != 8:
        logger.error(
            f"Architecture mismatch: Python must be 64-bit on {platform.system()} {machine}.\n"
            "  Install the 64-bit Python build from https://www.python.org/downloads/"
        )
        exit(1)

    searched = []

    # 1) Installed product locations
    libName = _LIB_NAMES[os_key]
    for installDir in _INSTALL_DIRS[os_key]:
        lib = installDir / libName
        searched.append(lib)
        if lib.exists():
            return lib.resolve()

    # 2) Local development build
    for devRoot in _DEV_ROOTS:
        for rel in rels:
            lib = devRoot / rel
            searched.append(lib)
            if lib.exists():
                lib = lib.resolve()
                os.chdir(lib.parent)
                return lib

    logger.error(
        "TACDev library not found.\n"
        "  Searched:\n"
        + "\n".join(f"    {p}" for p in searched) + "\n"
        "  Install QTAC/Alpaca or build the project first using build.bat / build.sh."
    )
    exit(1)


# TAC HANDLE
BAD_TAC_HANDLE = 0

# TAC RESULTS
NO_TAC_ERROR = 0
TAC_BUFFER_TOO_SMALL = 1
TAC_BAD_TAC_HANDLE = 2
TACDEV_COMMAND_NOT_FOUND = 3
TACDEV_BAD_INDEX = 4
TACDEV_INIT_FAILED = 5
TACDEV_COMMAND_TIMEOUT = 7
TACDEV_DEVICE_BUSY = 8


def GetErrorString(errorCode: int) -> str:
    errorDict: dict[int,str] = {
        0: "No TAC error",
        1: "TAC buffer is too small",
        2: "Bad TAC handle. Is the device open?",
        3: "TAC command not found",
        4: "Bad TAC index",
        # 5 is both TACDEV_INIT_FAILED and TAC_DEVICE_INACTIVE (TACException.h)
        5: "TAC initialization failed or TAC device inactive (closed or disconnected during the command)",
        6: "TAC Script variable was not found",
        7: "TAC command timed out waiting for completion",
        8: "TAC device busy: another command is still in progress",
    }
    return errorDict.get(errorCode, f"Error string cannot be determined. Error code: {errorCode}")


global __tacLib
global __alpacaVersionFunc
global __tacVersionFunc
global __getDeviceCountFunc
global __getDeviceFunc
global __getLoggingFunc
global __setLoggingFunc

try:
    tacLibrary = CDLL(_find_lib().as_posix())

    initResult = tacLibrary.InitializeTACDev()
    if initResult == TACDEV_INIT_FAILED:
        logger.error("TACDev failed to initialize. Please report this issue to support.")
        exit(1)

    __alpacaVersionFunc = tacLibrary.GetAlpacaVersion
    __tacVersionFunc = tacLibrary.GetTACVersion
    __getDeviceCountFunc = tacLibrary.GetDeviceCount
    __getDeviceFunc = tacLibrary.GetPortData
    __getLoggingFunc = tacLibrary.GetLoggingState
    __setLoggingFunc = tacLibrary.SetLoggingState

except Exception as error:
    logger.error(f"Error loading TACDev library. {error}")
    exit(1)


class TACDevice:
    def __init__(self, portName, description, serialNumber):
        self.__portName = portName
        self.__description = description
        self.__serialNumber = serialNumber
        self.__tacHandle = BAD_TAC_HANDLE

    def PortName(self) -> str:
        return self.__portName

    def Description(self) -> str:
        return self.__description

    def SerialNumber(self) -> str:
        return self.__serialNumber

    def Valid(self) -> bool:
        return self.__tacHandle != BAD_TAC_HANDLE

    def Open(self) -> bool:
        if self.__portName:
            portName = self.__portName.encode("utf-8")
            self.__tacHandle = self.__openByNameFunc(portName)

        if self.__tacHandle == BAD_TAC_HANDLE:
            if self.__serialNumber:
                serialNumber = self.__serialNumber.encode("utf-8")
                self.__tacHandle = self.__openByNameFunc(serialNumber)

        if self.__tacHandle != BAD_TAC_HANDLE:
            return True

        return False

    def Close(self) -> None:
        self.__tacHandle = self.__closeFunc(self.__tacHandle)

    def Get_Name(self) -> str:
        name = "Error: Port is closed"
        if self.__tacHandle != BAD_TAC_HANDLE:
            buf = create_string_buffer(1024)
            self.__nameFunc(self.__tacHandle, buf, sizeof(buf))
            name = buf.value.decode("cp1252")
        return name

    def GetFirmwareVersion(self):
        buf = create_string_buffer(1024)
        rc = self.__firmwareVersionFunc(self.__tacHandle, buf, sizeof(buf))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"GetFirmwareVersion returned: {GetErrorString(rc)}")
        return buf.value.decode("cp1252")

    def GetHardware(self):
        buf = create_string_buffer(1024)
        rc = self.__hardwareFunc(self.__tacHandle, buf, sizeof(buf))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetHardware returned {GetErrorString(rc)}")
        return buf.value.decode("cp1252")

    def Get_HardwareVersion(self):
        buf = create_string_buffer(1024)
        rc = self.__hardwareVersionFunc(self.__tacHandle, buf, sizeof(buf))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: Get_HardwareVersion returned {GetErrorString(rc)}")
        return buf.value.decode("cp1252")

    def Get_UUID(self):
        buf = create_string_buffer(1024)
        rc = self.__uuidFunc(self.__tacHandle, buf, sizeof(buf))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: Get_UUID returned {GetErrorString(rc)}")
        return buf.value.decode("cp1252")

    def Set_Button_Assert_Time(self, secondsToAssert):
        raise RuntimeError(f"Set_Button_Assert_Time deprecated.  This is now in the configurations")

    def Get_Button_Assert_Time(self):
        raise RuntimeError(f"Get_Button_Assert_Time deprecated.  This is now in the configurations")

    def SetExternalPowerControl(self, state):
        result = self.__setExternalPowerControlFunc(self.__tacHandle, state)
        return result

    def GetCommandCount(self):
        commandCount = c_int(0)
        result = self.__getCommandCount(self.__tacHandle, byref(commandCount))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetCommandCount returned {GetErrorString(result)}")
        return commandCount.value
    
    def GetCommand(self, commandIndex):
        buf = create_string_buffer(1024)
        result = self.__getCommand(self.__tacHandle, commandIndex, buf, sizeof(buf))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetCommand returned {GetErrorString(result)}")
        return buf.value.decode("cp1252")
    
    def GetQuickCommandCount(self):
        commandCount = c_int(0)
        result = self.__getQuickCommandCount(self.__tacHandle, byref(commandCount))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetQuickCommandCount returned {GetErrorString(result)}")
        return commandCount.value
    
    def GetQuickCommand(self, commandIndex):
        buf = create_string_buffer(1024)
        result = self.__getQuickCommand(self.__tacHandle, commandIndex, buf, sizeof(buf))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetQuickCommand returned {GetErrorString(result)}")
        return buf.value.decode("cp1252")

    def GetCommandState(self, command):
        commandStr = command.encode("utf-8")
        state = c_bool(False)
        result = self.__getCommandState(self.__tacHandle, commandStr, byref(state))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetCommandState returned {GetErrorString(result)}")
        return state.value

    def SendCommand(self, command, state):
        commandStr = command.encode("utf-8")
        result = self.__sendCommand(self.__tacHandle, commandStr, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: SendCommand returned {GetErrorString(result)}")

    def SetPin(self, pin, state):
        result = self.__setPin(self.__tacHandle, pin, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: SetPin returned {GetErrorString(result)}")

    def IsCommandQueueClear(self):
            state = c_bool(False)
            result = self.__isCommandQueueClearFunc(self.__tacHandle, byref(state))
            if result != NO_TAC_ERROR:
                raise RuntimeError(f"Error: IsCommandQueueClear returned {GetErrorString(result)}")
            return state.value

    def GetHelpText(self):
        buf = create_string_buffer(1)
        actualBufferSize = c_int(0)
        result = self.__helpText(self.__tacHandle, buf, sizeof(buf), byref(actualBufferSize))
        buf = create_string_buffer(actualBufferSize.value + 1)
        result = self.__helpText(self.__tacHandle, buf, sizeof(buf), byref(actualBufferSize))
        if result != NO_TAC_ERROR:
           raise RuntimeError(f"Error: GetHelpText returned {GetErrorString(result)}")
        return fr'{buf.value.decode("cp1252")}'

    def SetBatteryState(self, state):
        result = self.__setBatteryStateFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: SetBatteryState returned {GetErrorString(result)}")

    def GetBatteryState(self):
        state = c_bool(False)
        result = self.__getBatteryStateFunc(self.__tacHandle, byref(state))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetBatteryState returned {GetErrorString(result)}")
        return state.value

    def Usb0(self, state):
        result = self.__usb0Func(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: Usb0 returned {GetErrorString(result)}")

    def GetUsb0State(self):
        state = c_bool(False)
        rc = self.__getUsb0Func(self.__tacHandle, byref(state))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetUsb0State returned {GetErrorString(rc)}")
        return state.value

    def Usb1(self, state):
        result = self.__usb1Func(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: Usb1 returned {GetErrorString(result)}")

    def GetUsb1State(self):
        state = c_bool(False)
        rc = self.__getUsb1Func(self.__tacHandle, byref(state))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetUsb1State returned {GetErrorString(rc)}")
        return state.value

    def PowerKey(self, state):
        result = self.__powerKeyFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: PowerKey returned {GetErrorString(result)}")

    def GetPowerKeyState(self):
        state = c_bool(False)
        rc = self.__getPowerKeyFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetPowerKeyState returned {GetErrorString(rc)}")
        return state.value

    def VolumeUp(self, state):
        result = self.__volumeUpFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: VolumeUp returned {GetErrorString(result)}")

    def GetVolumeUpState(self):
        state = c_bool(False)
        rc = self.__getVolumeUpFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetVolumeUpState returned {GetErrorString(rc)}")
        return state.value

    def VolumeDown(self, state):
        result = self.__volumeDownFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: VolumeDown returned {GetErrorString(result)}")

    def GetVolumeDownState(self):
        state = c_bool(False)
        rc = self.__getVolumeDownFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetVolumeDownState returned {GetErrorString(rc)}")
        return state.value

    def DisconnectUIM1(self, state):
        result = self.__disconnectUIM1Func(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: DisconnectUIM1 returned {GetErrorString(result)}")

    def GetDisconnectUIM1State(self):
        state = c_bool(False)
        rc = self.__getDisconnectUIM1Func(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetDisconnectUIM1State returned {GetErrorString(rc)}")
        return state.value

    def DisconnectUIM2(self, state):
        result = self.__disconnectUIM2Func(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: DisconnectUIM2 returned {GetErrorString(result)}")

    def GetDisconnectUIM2State(self):
        state = c_bool(False)
        rc = self.__getDisconnectUIM2Func(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetDisconnectUIM2State returned {GetErrorString(rc)}")
        return state.value

    def DisconnectSDCard(self, state):
        result = self.__disconnectSDCardFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: DisconnectSDCard returned {GetErrorString(result)}")

    def GetDisconnectSDCardState(self):
        state = c_bool(False)
        rc = self.__getDisconnectSDCardFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetDisconnectSDCardState returned {GetErrorString(rc)}")
        return state.value

    def PrimaryEDL(self, state):
        result = self.__primaryEDLFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: PrimaryEDL returned {GetErrorString(result)}")

    def GetPrimaryEDLState(self):
        state = c_bool(False)
        rc = self.__getPrimaryEDLStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetPrimaryEDLState returned {GetErrorString(rc)}")
        return state.value

    def ForcePSHoldHigh(self, state):
        result = self.__forcePSHoldHighFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: ForcePSHoldHigh returned {GetErrorString(result)}")

    def GetForcePSHoldHighState(self):
        state = c_bool(False)
        rc = self.__getForcePSHoldHighStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetForcePSHoldHighState returned {GetErrorString(rc)}")
        return state.value

    def SecondaryEDL(self, state):
        result = self.__secondaryEDLFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: SecondaryEDL returned {GetErrorString(result)}")

    def GetSecondaryEDLState(self):
        state = c_bool(False)
        rc = self.__getSecondaryEDLStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetSecondaryEDLState returned {GetErrorString(rc)}")
        return state.value

    def SecondaryPM_RESIN_N(self, state):
        result = self.__secondaryPM_RESIN_NFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: SecondaryPM_RESIN_N returned {GetErrorString(result)}")

    def GetSecondaryPM_RESIN_NState(self):
        state = c_bool(False)
        rc = self.__getSecondaryPM_RESIN_NStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetSecondaryPM_RESIN_NState returned {GetErrorString(rc)}")
        return state.value

    def Eud(self, state):
        result = self.__eudFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: Eud returned {GetErrorString(result)}")

    def GetEUDState(self):
        state = c_bool(False)
        rc = self.__getEUDStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetEUDState returned {GetErrorString(rc)}")
        return state.value

    def HeadsetDisconnect(self, state):
        result = self.__headsetDisconnectFunc(self.__tacHandle, state)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: HeadsetDisconnect returned {GetErrorString(result)}")

    def GetHeadsetDisconnectState(self):
        state = c_bool(False)
        rc = self.__getHeadsetDisconnectStateFunc(self.__tacHandle, byref(state))
        if rc != 0:
            raise RuntimeError(f"Error: GetHeadsetDisconnectState returned {GetErrorString(rc)}")
        return state.value

    def SetName(self, newName):
        newNameStr = newName.encode("utf-8")
        rc = self.__setNameFunc(self.__tacHandle, newNameStr)
        if rc != 0:
            raise RuntimeError(f"Error: SetName returned {GetErrorString(rc)}")

    def GetResetCount(self):
        resetCount = c_int(0)
        rc = self.__getResetCountFunc(self.__tacHandle, byref(resetCount))
        if rc != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetResetCount returned {GetErrorString(rc)}")
        return resetCount.value

    def ClearResetCount(self):
        rc = self.__clearResetCountFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: ClearResetCount returned {GetErrorString(rc)}")
        return True

    def PowerOnButton(self):
        rc = self.__powerOnButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: PowerOnButton returned {GetErrorString(rc)}")
        return True

    def PowerOffButton(self):
        rc = self.__powerOffButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: PowerOffButton returned {GetErrorString(rc)}")
        return True

    def BootToFastBootButton(self):
        rc = self.__bootToFastBootButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: BootToFastBootButton returned {GetErrorString(rc)}")
        return True

    def BootToUEFIMenuButton(self):
        rc = self.__bootToUEFIMenuButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: BootToUEFIMenuButton returned {GetErrorString(rc)}")
        return True

    def BootToEDLButton(self):
        rc = self.__bootToEDLButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: BootToEDLButton returned {GetErrorString(rc)}")
        return True

    def BootToSecondaryEDLButton(self):
        rc = self.__bootToSecondaryEDLButtonFunc(self.__tacHandle)
        if rc != 0:
            raise RuntimeError(f"Error: BootToSecondaryEDLButton returned {GetErrorString(rc)}")
        return True

    def GetScriptVariableCount(self):
        scriptVariableCount = c_int(0)
        result = self.__getScriptVariableCountFunc(self.__tacHandle, byref(scriptVariableCount))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetScriptVariableCount returned {GetErrorString(result)}")
        return scriptVariableCount.value

    def GetScriptVariable(self, scriptVariableIndex):
        scriptVariableBuffer = create_string_buffer(1024)
        result = self.__getScriptVariableFunc(self.__tacHandle, scriptVariableIndex, scriptVariableBuffer, sizeof(scriptVariableBuffer))
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: GetScriptVariable returned {GetErrorString(result)}")
        return scriptVariableBuffer.value.decode("cp1252")

    def UpdateScriptVariableValue(self, scriptVariable, scriptVariableValue):
        scriptVariableStr = scriptVariable.encode("utf-8")
        scriptVariableValueStr = scriptVariableValue.encode("utf-8")
        result = self.__updateScriptVariableValueFunc(self.__tacHandle, scriptVariableStr, scriptVariableValueStr)
        if result != NO_TAC_ERROR:
            raise RuntimeError(f"Error: UpdateScriptVariableValue returned {GetErrorString(result)}")
        return result

    def SetupClassEntries(self, tacDll):
        self.__openByNameFunc = tacDll.OpenHandleByDescription
        self.__openByNameFunc.argtypes = [c_char_p]
        self.__openByNameFunc.restype = c_ulong

        self.__closeFunc = tacDll.CloseTACHandle
        self.__nameFunc = tacDll.GetName
        self.__firmwareVersionFunc = tacDll.GetFirmwareVersion
        self.__hardwareFunc = tacDll.GetHardware
        self.__hardwareVersionFunc = tacDll.GetHardwareVersion
        self.__uuidFunc = tacDll.GetUUID
        self.__setExternalPowerControlFunc = tacDll.SetExternalPowerControl

        self.__getCommandCount = tacDll.GetCommandCount
        self.__getCommand = tacDll.GetCommand
        self.__getQuickCommandCount = tacDll.GetQuickCommandCount
        self.__getQuickCommand = tacDll.GetQuickCommand
        self.__getCommandState = tacDll.GetCommandState
        self.__sendCommand = tacDll.SendCommand
        self.__setPin = tacDll.SetPinState
        self.__helpText = tacDll.GetHelpText

        self.__setBatteryStateFunc = tacDll.SetBatteryState
        self.__getBatteryStateFunc = tacDll.GetBatteryState
        self.__usb0Func = tacDll.Usb0
        self.__getUsb0Func = tacDll.GetUsb0State
        self.__usb1Func = tacDll.Usb1
        self.__getUsb1Func = tacDll.GetUsb1State
        self.__powerKeyFunc = tacDll.PowerKey
        self.__getPowerKeyFunc = tacDll.GetPowerKeyState
        self.__volumeUpFunc = tacDll.VolumeUp
        self.__getVolumeUpFunc = tacDll.GetVolumeUpState
        self.__volumeDownFunc = tacDll.VolumeDown
        self.__getVolumeDownFunc = tacDll.GetVolumeDownState
        self.__disconnectUIM1Func = tacDll.DisconnectUIM1
        self.__getDisconnectUIM1Func = tacDll.GetDisconnectUIM1State
        self.__disconnectUIM2Func = tacDll.DisconnectUIM2
        self.__getDisconnectUIM2Func = tacDll.GetDisconnectUIM2State
        self.__disconnectSDCardFunc = tacDll.DisconnectSDCard
        self.__getDisconnectSDCardFunc = tacDll.GetDisconnectSDCardState
        self.__primaryEDLFunc = tacDll.PrimaryEDL
        self.__getPrimaryEDLStateFunc = tacDll.GetPrimaryEDLState
        self.__secondaryEDLFunc = tacDll.SecondaryEDL
        self.__getSecondaryEDLStateFunc = tacDll.GetSecondaryEDLState
        self.__forcePSHoldHighFunc = tacDll.ForcePSHoldHigh
        self.__getForcePSHoldHighStateFunc = tacDll.GetForcePSHoldHighState
        self.__secondaryPM_RESIN_NFunc = tacDll.SecondaryPmResinN
        self.__getSecondaryPM_RESIN_NStateFunc = tacDll.GetSecondaryPmResinNState
        self.__eudFunc = tacDll.Eud
        self.__getEUDStateFunc = tacDll.GetEUDState
        self.__headsetDisconnectFunc = tacDll.HeadsetDisconnect
        self.__getHeadsetDisconnectStateFunc = tacDll.GetHeadsetDisconnectState
        self.__setNameFunc = tacDll.SetName
        self.__getResetCountFunc = tacDll.GetResetCount
        self.__clearResetCountFunc = tacDll.ClearResetCount

        self.__powerOnButtonFunc = tacDll.PowerOnButton
        self.__powerOffButtonFunc = tacDll.PowerOffButton
        self.__bootToFastBootButtonFunc = tacDll.BootToFastBootButton
        self.__bootToUEFIMenuButtonFunc = tacDll.BootToUEFIMenuButton
        self.__bootToEDLButtonFunc = tacDll.BootToEDLButton
        self.__bootToSecondaryEDLButtonFunc = tacDll.BootToSecondaryEDLButton

        self.__getScriptVariableCountFunc = tacDll.GetScriptVariableCount
        self.__getScriptVariableFunc = tacDll.GetScriptVariable
        self.__updateScriptVariableValueFunc = tacDll.UpdateScriptVariableValue

        self.__isCommandQueueClearFunc = tacDll.IsCommandQueueClear

def AlpacaVersion():
    buf = create_string_buffer(1024)
    __alpacaVersionFunc(buf, sizeof(buf))
    alpacaVersion = buf.value.decode("cp1252")
    return alpacaVersion


def TACVersion():
    buf = create_string_buffer(1024)
    __tacVersionFunc(buf, sizeof(buf))
    tacVersion = buf.value.decode("cp1252")
    return tacVersion

def GetLoggingState() -> bool:
    newState = c_bool(False)
    rc = __getLoggingFunc(byref(newState))
    if rc != NO_TAC_ERROR:
        raise RuntimeError(f"Error: GetLoggingState returned {GetErrorString(rc)}")
    
    return newState.value

def SetLoggingState(newState: bool) -> None:
    ns = c_bool(newState)
    rc = __setLoggingFunc(ns)
    if rc != NO_TAC_ERROR:
        raise RuntimeError(f"Error: SetLoggingState returned {GetErrorString(rc)}")

def GetDeviceCount():
    deviceCount = c_int(0)
    rc = __getDeviceCountFunc(byref(deviceCount))
    if rc != NO_TAC_ERROR:
        raise RuntimeError(f"Error: GetDeviceCount returned {GetErrorString(rc)}")
    
    return deviceCount.value

def GetDevice(deviceIndex):
    buf = create_string_buffer(1024)
    __getDeviceFunc(deviceIndex, buf, sizeof(buf))
    deviceAttributes = buf.value.decode("cp1252").split(";")
    if len(deviceAttributes) >= 3:
        tacDevice = TACDevice(deviceAttributes[0], deviceAttributes[1], deviceAttributes[2])
        tacDevice.SetupClassEntries(tacLibrary)
    else:
        tacDevice = None

    return tacDevice


def main() -> None:
    """
    Sample python program that demonstrates how TAC APIs
    can be used to power off and power on the TAC device and
    display relevant TAC device information.
    """
    # get the alpaca version
    alpacaVersion = AlpacaVersion()
    print("QTAC Version:", alpacaVersion)

    # get the TAC version
    tacVersion = TACVersion()
    print("TAC Version:", tacVersion)

    # get the count of TAC devices attached to the machine
    deviceCount = GetDeviceCount()
    if deviceCount > 0:
        index = 0
        # iterate over the device indexes and print the TAC device information
        while index < deviceCount:
            tacDevice = GetDevice(index)
            index += 1
            if tacDevice is not None:
                print(f"Found device with port name: {tacDevice.PortName()} and serial number: {tacDevice.SerialNumber()}")

        # get the TACDevice object for the first TAC device with index 0.
        tacDevice = GetDevice(0)
        if tacDevice is not None:
            # Open the TAC device
            if tacDevice.Open():
                print(f"Serial Number: {tacDevice.SerialNumber()}")
                print(f"Battery State: {tacDevice.GetBatteryState()}")
                tacDevice.SetBatteryState(True)
                # The delay of 2s provides a tester a window to view the physical device's state.
                # It does not have any significance in the automation workflow
                time.sleep(2)
                print(f"Battery State: {tacDevice.GetBatteryState()}")
                
                tacDevice.SetBatteryState(False)
                # The delay of 2s provides a tester a window to view the physical device's state.
                # It does not have any significance in the automation workflow
                time.sleep(2)
                print(f"Battery State: {tacDevice.GetBatteryState()}")

                print(f"Command count: {tacDevice.GetCommandCount()}")

                exampleCommand = tacDevice.GetCommand(1)
                print(f"Get command: {exampleCommand}")
                print(f"Get battery command state: {tacDevice.GetCommandState('battery')}")

                print(f"Get quick settings command count: {tacDevice.GetQuickCommandCount()}")
                exampleQuickCommand = tacDevice.GetQuickCommand(1)
                print(f"Quick settings command: {exampleQuickCommand}")

                print("\n*****************************\nHelp Text for the TAC device:\n*****************************\n")
                print(tacDevice.GetHelpText())

                print(f"Get variable count: {tacDevice.GetScriptVariableCount()}")
                getScriptVariable = tacDevice.GetScriptVariable(1)
                print(f"Get variable value: {getScriptVariable}")

                updateScriptVariable = tacDevice.UpdateScriptVariableValue('fastboot', '9000')
                print(f"Variable update result: {updateScriptVariable}")

                getScriptVariable = tacDevice.GetScriptVariable(1)
                print(f"Get updated variable value: {getScriptVariable}")

                tacDevice.Close()
            else:
                print(f"Device with port number: {tacDevice.PortName()} cannot be opened.")
        else:
            print(f"Device with port number: {tacDevice.PortName()} not found.")


if __name__ == "__main__":
    main()
