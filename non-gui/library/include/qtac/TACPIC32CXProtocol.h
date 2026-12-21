// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy
// Qt-free reimplementation of TACPIC32CXProtocol from qcommon-console.

#pragma once

#include <qtac/ProtocolInterface.h>
#include <qtac/ReceiveInterface.h>

#include <cstdint>
#include <string>
#include <vector>

namespace qtac {

class TACDriveThread;

class TACPIC32CXProtocol :
    public ProtocolInterface,
    public ReceiveInterface
{
public:
    TACPIC32CXProtocol();
    ~TACPIC32CXProtocol() override;

    TACPIC32CXProtocol(const TACPIC32CXProtocol&)            = delete;
    TACPIC32CXProtocol& operator=(const TACPIC32CXProtocol&) = delete;

    void setTACDriveTrain(TACDriveThread* tacDriveTrain);

    uint32_t sendCommand(const qtac::ByteArray& command,
                         const Arguments&   arguments,
                         bool               console          = false,
                         ReceiveInterface*  receiveInterface = nullptr,
                         bool               shouldStore      = true);

    void endTransaction(ReceiveInterface* receiveInterface = nullptr);
    void sendHelpCommand();

    // ReceiveInterface
    void receive(FramePackage& framePackage) override;

    // ProtocolInterface timing hook
    void idle() override;

protected:
    void frameComplete(const qtac::ByteArray& completedFrame) override;
    void badFrame(const qtac::ByteArray& completedFrame)      override;

private:
    TACDriveThread* _tacDriveTrain{nullptr};
    uint64_t        _tickCount{0};
    qtac::ByteArray _currentCommand;

    // Accumulated response lines for the current pending frame.
    std::vector<qtac::ByteArray> _responseLines;
};

} // namespace qtac
