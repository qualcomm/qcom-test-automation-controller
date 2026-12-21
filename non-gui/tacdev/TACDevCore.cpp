// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "TACDevCore.h"

#include <qtac/FTDIDevice.h>
#include <qtac/PSOCDevice.h>
#include <qtac/PIC32CXDevice.h>
#include <qtac/TACLiteDriveThread.h>
#include <qtac/TACPSOCDriveThread.h>
#include <qtac/TACPIC32CXDriveThread.h>

#include "qtac_log_dir.h"

// ---------------------------------------------------------------------------

TAC_RESULT DevTACCore::getDeviceCount(int* deviceCount)
{
    *deviceCount = 0;

    FTDIDevice::updateAlpacaDevices();
    PSOCDevice::updateAlpacaDevices();
    PIC32CXDevice::updateAlpacaDevices();

    _AlpacaDevice::getAlpacaDevices(_alpacaDevices);
    *deviceCount = static_cast<int>(_alpacaDevices.size());

    return NO_TAC_ERROR;
}

TAC_HANDLE DevTACCore::openHandleByDescription(const char* portName)
{
    // Return existing handle if device is already open.
    for (const auto& kv : _openDevices)
    {
        const auto& handle = kv.first;
        const auto& dev    = kv.second;
        if (dev->portName() == portName)
            return handle;
        if (dev->serialNumber().contains(portName))
            return handle;
    }

    // Ensure device list is fresh for all board types.
    FTDIDevice::updateAlpacaDevices();
    PSOCDevice::updateAlpacaDevices();
    PIC32CXDevice::updateAlpacaDevices();

    AlpacaDevice dev = _AlpacaDevice::findAlpacaDevice(
        qtac::ByteArray(portName));
    if (!dev)
    {
        setLastError(qtac::ByteArray(portName) + " not found.");
        return kBadHandle;
    }

    // Create and inject the concrete drive thread.
    qtac::TACDriveThread* dt = nullptr;
    switch (dev->debugBoardType())
    {
    case ePSOC:
        dt = new qtac::TACPSOCDriveThread(dev->hash());
        break;
    case ePIC32CXAuto:
        dt = new qtac::TACPIC32CXDriveThread(dev->hash());
        break;
    case eFTDI:
    default:
        dt = new qtac::TACLiteDriveThread(dev->hash());
        break;
    }
    dev->setDriveThread(dt);

    // Subscribe to error events.
    dev->onError.connect([this](const qtac::ByteArray& msg) {
        setLastError(msg);
    });

    if (!dev->open())
    {
        setLastError(dev->getLastError().isEmpty()
            ? qtac::ByteArray(portName) + " can't be opened."
            : dev->getLastError());
        dev->setDriveThread(nullptr);
        delete dt;
        dev->close();
        return kBadHandle;
    }

    TAC_HANDLE handle = dev->hash();

    // Attach a log file if logging is enabled.
    if (_loggingEnabled)
        attachLog(handle, dt);

    _openDevices[handle] = dev;
    _driveThreads[handle] = dt;
    return handle;
}

void DevTACCore::attachLog(TAC_HANDLE handle, qtac::TACDriveThread* dt)
{
    qtac::ThreadedLog log = qtac::_ThreadedLog::createThreadedLog();
    // Build an absolute path matching the legacy TAC.exe Documents layout:
    //   Windows: %USERPROFILE%\Documents\QTAC\TACDev\logs\TACDevMMdd_HHmmss.log
    //   Linux:   ~/Documents/QTAC/TACDev/logs/TACDevMMdd_HHmmss.log
    std::string dir = qtacLogDir("TACDev");
    qtac::ByteArray logFileName = qtac::_ThreadedLog::createLogName("TACDev");
    qtac::ByteArray logPath;
    if (!dir.empty())
    {
#ifdef _WIN32
        logPath = qtac::ByteArray((dir + "\\" ).c_str()) + logFileName;
#else
        logPath = qtac::ByteArray((dir + "/").c_str()) + logFileName;
#endif
    }
    else
    {
        logPath = logFileName; // CWD fallback
    }
    log->open(logPath);
    dt->onLogLine.connect([log](const qtac::ByteArray& line) {
        log->addLogEntry(line);
    });
    _logs[handle] = log;
}

TAC_RESULT DevTACCore::closeHandle(TAC_HANDLE tacHandle)
{
    auto it = _openDevices.find(tacHandle);
    if (it == _openDevices.end())
        return TACDEV_BAD_TAC_HANDLE;

    AlpacaDevice dev = it->second;
    dev->close();

    auto dtIt = _driveThreads.find(tacHandle);
    if (dtIt != _driveThreads.end())
    {
        qtac::TACDriveThread* dt = dtIt->second;
        if (dt)
        {
            dt->shutDown();
            delete dt;
        }
        dev->setDriveThread(nullptr);
        _driveThreads.erase(dtIt);
    }

    auto logIt = _logs.find(tacHandle);
    if (logIt != _logs.end())
    {
        logIt->second->close();
        _logs.erase(logIt);
    }

    _openDevices.erase(it);
    return NO_TAC_ERROR;
}

AlpacaDevice DevTACCore::getAlpacaDevice(TAC_HANDLE tacHandle)
{
    auto it = _openDevices.find(tacHandle);
    if (it != _openDevices.end())
        return it->second;

    setLastError("Bad TAC Handle");
    return AlpacaDevice(nullptr);
}
