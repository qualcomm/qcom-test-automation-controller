// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of TACPSOCDriveThread from qcommon-console.
// QSerialPort  -> qtac::SerialPort
// Qt signals   -> std::function<> callbacks (inherited from TACDriveThread)

#pragma once

#include <qtac/TACDriveThread.h>
#include <qtac/TACPSOCProtocol.h>
#include <qtac/SerialPort.h>
#include <qtac/SerialPortInfo.h>
#include <qtac/TACPSOCLegacyCommands.h>

#include <memory>

namespace qtac {

class TACPSOCDriveThread : public TACDriveThread
{
public:
    explicit TACPSOCDriveThread(HashType hash);
    ~TACPSOCDriveThread() override;

    TACPSOCDriveThread(const TACPSOCDriveThread&)            = delete;
    TACPSOCDriveThread& operator=(const TACPSOCDriveThread&) = delete;

    qtac::String locked() { return {}; }

    // Returns the serial-port open error message (if any) from the last
    // openSerialDevice() call.  Empty if no error occurred.
    qtac::ByteArray portOpenError() const;

    // --- DriveThread ---
    void run() override;

    // --- TACDriveThread interface ---
    void sendCommand(const qtac::ByteArray& command,
                     bool              console          = false,
                     ReceiveInterface* receiveInterface = nullptr,
                     bool              shouldStore      = true) override;

    void endTransaction(ReceiveInterface* receiveInterface = nullptr);

    bool setPinState(uint64_t pin, bool state) override;
    void setAddressPinState(const qtac::ByteArray& i2cAddress, uint16_t pin, bool state) override;
    void sendCommandSequence(CommandEntries& commandEntries) override;

    int  getResetCount()  override;
    void clearResetCount() override;

    void i2CReadRegister(uint32_t addr, uint32_t reg) override;
    void i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data) override;

    void setName(const qtac::ByteArray& newName) override;

    // --- SendInterface ---
    uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments,
                  bool console, ReceiveInterface* receiveInterface,
                  bool store = true) override;
    bool ready() override;

    bool connected() const { return _connected; }

    PSOCLegacyCommands* legacyCommands() { return &_legacyCommands; }

    // --- ReceiveInterface ---
    void receive(FramePackage& framePackage) override;

protected:
    bool openSerialDevice();

    void setupConnected() override;
    void setupDiscovery() override;

private:
    TACPSOCProtocol              _tacProtocol;
    PSOCLegacyCommands           _legacyCommands;
    bool                         _connected{false};
    SerialPortInfo               _tacPortInfo;
    std::unique_ptr<SerialPort>  _serialPort;
    bool                         _readyRead{false};
    int                          _versionRetryCount{1};

    mutable std::mutex           _portOpenErrorMutex;
    qtac::ByteArray              _portOpenError;

    bool readSerialData();

    void handleGetNameResponse(FramePackage& framePackage);
    void handleGetResetCount(FramePackage& framePackage);
    void handleI2CRead(FramePackage& framePackage);
    void handleI2CWrite(FramePackage& framePackage);
    void handleSetPin(FramePackage& framePackage);
    void handlePlatformID(FramePackage& framePackage);
    void handleSetName(FramePackage& framePackage);
    void handleUUIDResponse(FramePackage& framePackage);
    void handleVersionResponse(FramePackage& framePackage);
};

} // namespace qtac
