// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#pragma once

#include "TACDev.h"

#include <qtac/AlpacaDevice.h>
#include <qtac/ByteArray.h>
#include <qtac/TACDriveThread.h>
#include <qtac/ThreadedLog.h>

#include <unordered_map>

// Qt-free core for TACDev.dll.
// Manages the table of open device handles.
class DevTACCore
{
public:
    DevTACCore() = default;
    ~DevTACCore() = default;

    // Open a device by port name (or serial number) and return its handle.
    // Returns kBadHandle on failure.
    TAC_HANDLE openHandleByDescription(const char* portName);

    // Close and remove a handle.
    TAC_RESULT closeHandle(TAC_HANDLE tacHandle);

    // Refresh the device list (all board types) and return the count.
    TAC_RESULT getDeviceCount(int* deviceCount);

    // Look up a device by handle.  Returns nullptr on bad handle.
    AlpacaDevice getAlpacaDevice(TAC_HANDLE tacHandle);

    // Returns the most-recently-enumerated device list.
    const AlpacaDevices& alpacaDevices() const { return _alpacaDevices; }

    // Logging state — controls whether a ThreadedLog file is opened per device.
    void setLoggingState(bool state) { _loggingEnabled = state; }
    bool getLoggingState() const     { return _loggingEnabled; }

    // Last error string.
    qtac::ByteArray lastError() const { return _lastError; }
    void setLastError(const qtac::ByteArray& err) { _lastError = err; }

private:
    // Start a log file for a drive thread (called from openHandleByDescription
    // when logging is enabled).
    void attachLog(TAC_HANDLE handle, qtac::TACDriveThread* dt);

    AlpacaDevices  _alpacaDevices;
    std::unordered_map<TAC_HANDLE, AlpacaDevice>          _openDevices;
    std::unordered_map<TAC_HANDLE, qtac::TACDriveThread*> _driveThreads;
    std::unordered_map<TAC_HANDLE, qtac::ThreadedLog>     _logs;
    qtac::ByteArray _lastError;
    bool            _loggingEnabled{false};
};
