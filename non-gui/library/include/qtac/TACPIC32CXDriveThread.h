// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy
// Qt-free reimplementation of TACPIC32CXDriveThread from qcommon-console.

#pragma once

#include <qtac/TACDriveThread.h>
#include <qtac/TACPIC32CXProtocol.h>
#include <qtac/SerialPort.h>
#include <qtac/SerialPortInfo.h>

#include <memory>

namespace qtac {

class TACPIC32CXDriveThread : public TACDriveThread
{
public:
    explicit TACPIC32CXDriveThread(HashType hash);
    ~TACPIC32CXDriveThread() override;

    TACPIC32CXDriveThread(const TACPIC32CXDriveThread&)            = delete;
    TACPIC32CXDriveThread& operator=(const TACPIC32CXDriveThread&) = delete;

    qtac::String locked() { return {}; }

    // --- DriveThread ---
    void run() override;

    // --- TACDriveThread interface ---
    void sendCommand(const qtac::ByteArray& command,
                     bool              console          = false,
                     ReceiveInterface* receiveInterface = nullptr,
                     bool              shouldStore      = true) override;

    void endTransaction(ReceiveInterface* receiveInterface = nullptr);

    bool setPinState(uint64_t pin, bool state) override;
    void sendCommandSequence(CommandEntries& commandEntries) override;

    // PIC32CX does not use reset count.
    int  getResetCount()  override { return 0; }
    void clearResetCount() override {}

    static const int kTransportResetSettleMs{500};
    static const int kTransportResetHandshakeMs{5000};

    // PIC32CX does not use I2C.
    void i2CReadRegister(uint32_t /*addr*/, uint32_t /*reg*/)                   override {}
    void i2CWriteRegister(uint32_t /*addr*/, uint32_t /*reg*/, uint32_t /*data*/) override {}

    void setName(const qtac::ByteArray& newName) override;

    // --- SendInterface ---
    uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments,
                  bool console, ReceiveInterface* receiveInterface,
                  bool store = true) override;
    bool ready() override;

    // --- ReceiveInterface ---
    void receive(FramePackage& framePackage) override;

protected:
    bool openSerialDevice();
    bool performTransportReset() override;
    bool drainHandshake();

    void setupConnected() override;
    void setupDiscovery() override;

private:
    TACPIC32CXProtocol              _tacProtocol;
    bool                            _connected{false};
    SerialPortInfo                  _tacPortInfo;
    std::unique_ptr<SerialPort>     _serialPort;
    bool                            _readyRead{false};
    qtac::ByteArray                 _serialBuffer;

    bool readSerialData();

    void handleSetPin(FramePackage& framePackage);
    void handleVersionResponse(FramePackage& framePackage);
    void handleClearBuffer(FramePackage& framePackage);
};

} // namespace qtac
