// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACLiteCommand from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>
#include <qtac/SendInterface.h>

#include <cstdint>

namespace qtac {

class ReceiveInterface;

// -----------------------------------------------------------------------
// TACLiteCommand
//
// RAII command builder for the FTDI (TAC Lite) drive thread.
// On destruction the destructor automatically enqueues an EndTransaction.
// -----------------------------------------------------------------------
class TACLiteCommand
{
public:
    TACLiteCommand(SendInterface* sender, ReceiveInterface* receiver);
    ~TACLiteCommand();

    TACLiteCommand(const TACLiteCommand&)            = delete;
    TACLiteCommand& operator=(const TACLiteCommand&) = delete;

    void version();
    void name();
    void uuid();

    void setPinState(uint16_t pin, bool state);

    void battery(bool state);
    void usb0(bool state);
    void usb1(bool state);

    void externalPowerControl(bool state);

    void powerKey(bool state);
    void volumeUp(bool state);
    void volumeDown(bool state);

    void setName(const qtac::ByteArray& newName);

    void getResetCount();
    void clearResetCount();

    void i2CReadRegister(uint32_t addr, uint32_t reg);
    void i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data);

    void send(const qtac::ByteArray& command, const Arguments& arguments,
              bool console, bool store = true);
    void addDelay(uint32_t delayInMilliSeconds);
    void addLogComment(const qtac::ByteArray& comment);
    void addEndTransaction();

    // Switches
    void disconnectUIM1Button(bool state);
    void disconnectUIM2Button(bool state);
    void forcePSHoldHigh(bool state);
    void disconnectSDCard(bool state);
    void primaryEDL(bool state);
    void secondaryEDL(bool state);
    void secondaryPMResinN(bool state);
    void eud(bool state);
    void platformID();
    void headsetDisconnect(bool state);

private:
    ReceiveInterface* _receiver;
    SendInterface*    _sender;
    bool              _ready;
};

} // namespace qtac
