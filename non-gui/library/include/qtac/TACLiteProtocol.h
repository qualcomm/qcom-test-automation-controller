// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACLiteProtocol from qcommon-console.
// Removes QObject / Q_INTERFACES / Q_OBJECT; no Qt event loop.

#pragma once

#include <qtac/ProtocolInterface.h>
#include <qtac/ReceiveInterface.h>
#include <qtac/SendInterface.h>

#include <cstdint>
#include <string>

namespace qtac {

class TACDriveThread;

// -----------------------------------------------------------------------
// TACLiteProtocol
//
// Thin protocol layer for the FTDI TAC Lite drive thread.
// Owns a TACLiteCoder and forwards received frames to TACDriveThread.
// -----------------------------------------------------------------------
class TACLiteProtocol :
    public ProtocolInterface,
    public ReceiveInterface
{
public:
    TACLiteProtocol();
    ~TACLiteProtocol() override;

    TACLiteProtocol(const TACLiteProtocol&)            = delete;
    TACLiteProtocol& operator=(const TACLiteProtocol&) = delete;

    void setTACDriveTrain(TACDriveThread* tacDriveTrain);

    uint32_t sendCommand(const qtac::ByteArray& command, const Arguments& arguments,
                         bool console = false,
                         ReceiveInterface* receiveInterface = nullptr,
                         bool shouldStore = true);

    void endTransaction(ReceiveInterface* receiveInterface = nullptr);
    void sendHelpCommand();

    // ReceiveInterface
    void receive(FramePackage& framePackage) override;

    // ProtocolInterface
    void idle() override;

protected:
    void frameComplete(const qtac::ByteArray& completedFrame) override;
    void badFrame(const qtac::ByteArray& completedFrame)      override;

private:
    TACDriveThread* _tacDriveTrain{nullptr};
    uint64_t        _tickCount{0};
    qtac::ByteArray _currentCommand;
};

} // namespace qtac
