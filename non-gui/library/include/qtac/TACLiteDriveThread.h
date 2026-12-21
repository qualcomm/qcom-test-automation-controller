// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACLiteDriveThread from qcommon-console.

#pragma once

#include <qtac/TACDriveThread.h>
#include <qtac/TACLiteProtocol.h>
#include <qtac/FTDIChipset.h>
#include <qtac/FTDIPinSet.h>

namespace qtac {

// -----------------------------------------------------------------------
// TACLiteDriveThread
//
// Concrete drive thread for FTDI-based TAC Lite hardware.
// run() loop:
//   1. Opens the FTDI device.
//   2. Fires initial status callbacks (hardware/firmware version, name, etc.)
//   3. Dequeues FramePackages and services them via FTDIChipset::write().
// -----------------------------------------------------------------------
class TACLiteDriveThread : public TACDriveThread
{
public:
    explicit TACLiteDriveThread(HashType hash);
    ~TACLiteDriveThread() override;

    TACLiteDriveThread(const TACLiteDriveThread&)            = delete;
    TACLiteDriveThread& operator=(const TACLiteDriveThread&) = delete;

    void setPinSets(FTDIPinSets pinsets) override { _pinsets = pinsets; }

    void setInvertMask(uint8_t mask)
    {
        if (_ftdiChipset)
            _ftdiChipset->setInvertMask(mask);
    }

    // DriveThread
    void run() override;

    // TACDriveThread interface
    void sendCommand(const qtac::ByteArray& command, bool console = false,
                     ReceiveInterface* receiveInterface = nullptr,
                     bool shouldStore = true)              override;

    void externalPowerControl(bool state);

    bool setPinState(uint64_t pin, bool state)             override;
    void sendCommandSequence(CommandEntries& commandEntries) override;

    int  getResetCount()  override;
    void clearResetCount() override;

    void i2CReadRegister(uint32_t addr, uint32_t reg)                  override;
    void i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data)  override;

    // Override setName — FTDI device ignores rename requests.
    void setName(const qtac::ByteArray& newName) override;

    // SendInterface
    uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments,
                  bool console, ReceiveInterface* receiveInterface,
                  bool store = true) override;
    bool ready() override;

    // ReceiveInterface
    void receive(FramePackage& framePackage) override;

    qtac::String portDescription();

protected:
    bool openFTDIDevice();

    void setupConnected() override;
    void setupDiscovery() override;

private:
    TACLiteProtocol _tacProtocol;
    bool            _connected{false};
    FTDIPinSets     _pinsets{eA | eB | eC | eD};  // try all; empty segments are skipped
    FTDIChipset     _ftdiChipset;   // std::shared_ptr<_FTDIChipset>

    void handleIdle(FramePackage& framePackage);
    void handlePlatformID(FramePackage& framePackage);
    void handleSetName(FramePackage& framePackage);
    void handleSetPin(FramePackage& framePackage);
    void handleUUIDResponse(FramePackage& framePackage);
    void handleVersionResponse(FramePackage& framePackage);

    bool getElectricalPinValue(HashType commandHash, const Arguments& arguments);
};

} // namespace qtac
