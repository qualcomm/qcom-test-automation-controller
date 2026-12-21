// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Command from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>
#include <qtac/SendInterface.h>
#include <qtac/ReceiveInterface.h>

#include <cstdint>

namespace qtac {

// -----------------------------------------------------------------------
// TACSTM32Command
//
// RAII command builder for the STM32 HID (BugHopper V2) drive thread.
// Destructor automatically enqueues an EndTransaction.
// -----------------------------------------------------------------------
class TACSTM32Command
{
public:
    TACSTM32Command(SendInterface* sender, ReceiveInterface* receiver);
    ~TACSTM32Command();

    TACSTM32Command(const TACSTM32Command&)            = delete;
    TACSTM32Command& operator=(const TACSTM32Command&) = delete;

    void setPinState(uint16_t pin, bool state);

    void send(const qtac::ByteArray& command, const Arguments& arguments,
              bool console, bool store = true);
    void addDelay(uint32_t delayInMilliSeconds);
    void addLogComment(const qtac::ByteArray& comment);
    void addEndTransaction();

private:
    ReceiveInterface* _receiver;
    SendInterface*    _sender;
    bool              _ready;
};

} // namespace qtac
