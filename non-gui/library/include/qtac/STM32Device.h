// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of STM32Device from qcommon-console.

#pragma once

#include <qtac/AlpacaDevice.h>
#include <qtac/STM32PlatformConfiguration.h>

// -----------------------------------------------------------------------
// STM32HIDDeviceInfo — enumeration result for a single HID path
// -----------------------------------------------------------------------
struct STM32HIDDeviceInfo
{
    HashType        _hash{0};
    qtac::ByteArray _devicePath;
    qtac::ByteArray _serialNumber;
};

using STM32HIDDeviceInfoList = qtac::List<STM32HIDDeviceInfo>;

// -----------------------------------------------------------------------
// STM32Device
//
// _AlpacaDevice subclass for the BugHopper V2 (STM32 HID hardware).
// HID transport is encapsulated here; drive thread calls openTransport(),
// write(), and close() to access the raw hidapi handle.
// -----------------------------------------------------------------------
class STM32Device : public _AlpacaDevice
{
public:
    STM32Device()  = default;
    ~STM32Device() override;

    // --- Static device registry ---
    static uint32_t updateAlpacaDevices();

    // --- HID enumeration ---
    static STM32HIDDeviceInfoList enumerateHIDDevices();
    static qtac::ByteArray vtpPortName(const qtac::ByteArray& serialNumber);

    // --- _AlpacaDevice ---
    bool open()          override;
    void buildMapping()  override;
    void buildCommandList();
    void setPinState(PinID pin, bool state) override;

    // --- HID transport (called from TACSTM32DriveThread) ---
    bool openTransport();
    bool write(const qtac::ByteArray& report);
    void close();

private:
    _STM32PlatformConfiguration* _stm32PlatformConfiguration{nullptr};
    qtac::ByteArray              _devicePath;
    void*                        _hidHandle{nullptr};
};
