// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACPSOCCommand from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>

#include <cstdint>

namespace qtac {

class ReceiveInterface;
class SendInterface;

class TACPSOCCommand
{
public:
    TACPSOCCommand(SendInterface* sender, ReceiveInterface* receiver);
    ~TACPSOCCommand();

    TACPSOCCommand(const TACPSOCCommand&)            = delete;
    TACPSOCCommand& operator=(const TACPSOCCommand&) = delete;

    void version();
    void name();
    void uuid();

    void setPinState(uint16_t pin, bool state);
    void setAddressPinState(const qtac::ByteArray& i2cAddress, uint16_t pin, bool state);

    void setName(const qtac::ByteArray& newName);

    void getResetCount();
    void clearResetCount();

    void i2CReadRegister(uint32_t addr, uint32_t reg);
    void i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data);

    void platformID();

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
