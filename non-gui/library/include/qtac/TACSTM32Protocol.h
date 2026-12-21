// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Protocol from qcommon-console.

#pragma once

#include <qtac/ProtocolInterface.h>
#include <qtac/ReceiveInterface.h>
#include <qtac/TACSTM32Coder.h>

namespace qtac {

class TACDriveThread;

// -----------------------------------------------------------------------
// TACSTM32Protocol
//
// Write-only protocol for the STM32 HID (BugHopper V2) hardware.
// No response lines are accumulated — the device sends no framed replies.
// -----------------------------------------------------------------------
class TACSTM32Protocol : public ProtocolInterface, public ReceiveInterface
{
public:
    TACSTM32Protocol();
    ~TACSTM32Protocol() override;

    TACSTM32Protocol(const TACSTM32Protocol&)            = delete;
    TACSTM32Protocol& operator=(const TACSTM32Protocol&) = delete;

    void setTACDriveTrain(TACDriveThread* tacDriveTrain);

    // ProtocolInterface / SendInterface
    uint32_t sendCommand(const qtac::ByteArray& command,
                         const Arguments& arguments,
                         bool console,
                         ReceiveInterface* receiveInterface,
                         bool shouldStore);

    void endTransaction(ReceiveInterface* receiveInterface);

    // ReceiveInterface
    void receive(FramePackage& framePackage) override;

    // ProtocolInterface callbacks — no-ops for a write-only device
    void idle()                                              override;
    void frameComplete(const qtac::ByteArray& completedFrame) override;
    void badFrame(const qtac::ByteArray& completedFrame)      override;

private:
    TACDriveThread* _tacDriveTrain{nullptr};
};

} // namespace qtac
