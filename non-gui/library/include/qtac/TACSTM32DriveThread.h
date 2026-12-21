// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32DriveThread from qcommon-console.

#pragma once

#include <qtac/TACDriveThread.h>
#include <qtac/TACSTM32Protocol.h>

// Forward declaration (global scope — STM32Device is not in namespace qtac)
class STM32Device;

namespace qtac {

// -----------------------------------------------------------------------
// TACSTM32DriveThread
//
// Concrete drive thread for STM32 HID (BugHopper V2) hardware.
// The device is write-only: no responses are read back.
// run() loop:
//   1. Opens the HID transport via STM32Device::openTransport().
//   2. Fires initial status callbacks.
//   3. Dequeues FramePackages and writes them via STM32Device::write().
// -----------------------------------------------------------------------
class TACSTM32DriveThread : public TACDriveThread
{
public:
    explicit TACSTM32DriveThread(HashType hash);
    ~TACSTM32DriveThread() override;

    TACSTM32DriveThread(const TACSTM32DriveThread&)            = delete;
    TACSTM32DriveThread& operator=(const TACSTM32DriveThread&) = delete;

    // --- DriveThread ---
    void run() override;

    // --- TACDriveThread interface ---
    void sendCommand(const qtac::ByteArray& command,
                     bool              console          = false,
                     ReceiveInterface* receiveInterface = nullptr,
                     bool              shouldStore      = true) override;

    bool setPinState(uint64_t pin, bool state)               override;
    void sendCommandSequence(CommandEntries& commandEntries)  override;

    int  getResetCount()   override;
    void clearResetCount() override;

    void i2CReadRegister(uint32_t addr, uint32_t reg)                  override;
    void i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data)  override;

    void setName(const qtac::ByteArray& newName) override;

    // --- SendInterface ---
    uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments,
                  bool console, ReceiveInterface* receiveInterface,
                  bool store = true) override;
    bool ready() override;

    // --- ReceiveInterface ---
    void receive(FramePackage& framePackage) override;

protected:
    bool openSTM32Device();

    void setupConnected() override;
    void setupDiscovery() override;

private:
    TACSTM32Protocol  _tacProtocol;
    STM32Device*      _stm32Device{nullptr};
    bool              _connected{false};
};

} // namespace qtac
