// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACPSOCProtocol from qcommon-console.
// QObject / Q_INTERFACES removed; ReceiveInterface inherited directly.

#pragma once

#include <qtac/ProtocolInterface.h>
#include <qtac/ReceiveInterface.h>

#include <cstdint>
#include <string>

class PSOCLegacyCommands;

namespace qtac {

class TACDriveThread;

class TACPSOCProtocol :
    public ProtocolInterface,
    public ReceiveInterface
{
public:
    TACPSOCProtocol();
    ~TACPSOCProtocol() override;

    TACPSOCProtocol(const TACPSOCProtocol&)            = delete;
    TACPSOCProtocol& operator=(const TACPSOCProtocol&) = delete;

    void setTACDriveTrain(TACDriveThread* tacDriveTrain);
    void setLegacyCommands(PSOCLegacyCommands* legacyCommands);

    uint32_t sendCommand(const qtac::ByteArray& command,
                         const Arguments&   arguments,
                         bool               console        = false,
                         ReceiveInterface*  receiveInterface = nullptr,
                         bool               shouldStore    = true);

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
