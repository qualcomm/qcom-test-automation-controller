// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy
// Qt-free reimplementation of TACPIC32CXCommand from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>

#include <cstdint>

namespace qtac {

class ReceiveInterface;
class SendInterface;

class TACPIC32CXCommand
{
public:
    TACPIC32CXCommand(SendInterface* sender, ReceiveInterface* receiver);
    ~TACPIC32CXCommand();

    TACPIC32CXCommand(const TACPIC32CXCommand&)            = delete;
    TACPIC32CXCommand& operator=(const TACPIC32CXCommand&) = delete;

    void version();
    void name();
    void uuid();

    void setPinState(uint16_t pin, bool state);

    void setName(const qtac::ByteArray& newName);

    void platformID();
    void clearBuffer();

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
