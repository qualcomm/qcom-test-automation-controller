// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#include <qtac/TACPSOCCommand.h>
#include <qtac/ReceiveInterface.h>
#include <qtac/SendInterface.h>

#include <cassert>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// Command string constants
static const qtac::ByteArray kVersionCommand          {"Version"};
static const qtac::ByteArray kGetNameCommand          {"Get Name"};
static const qtac::ByteArray kSetNameCommand          {"Set Name"};
static const qtac::ByteArray kGetUUIDCommand          {"Get UUID"};
static const qtac::ByteArray kGetPlatformIDCommand    {"Get Platform ID"};
static const qtac::ByteArray kGetResetCountCommand    {"Get Reset Count"};
static const qtac::ByteArray kClearResetCountCommand  {"Clear Reset Count"};
static const qtac::ByteArray kSetPinCommand           {"SetPin"};
static const qtac::ByteArray kI2CReadRegisterCommand  {"I2C Read Register"};
static const qtac::ByteArray kI2CReadRegisterValueCommand {"I2C Read Register Value"};
static const qtac::ByteArray kI2CWriteRegisterCommand {"I2C Write Register"};

namespace qtac {

TACPSOCCommand::TACPSOCCommand(SendInterface* sender, ReceiveInterface* receiver)
    : _receiver(receiver)
    , _sender(sender)
    , _ready(false)
{
    assert(_receiver != nullptr);
    assert(_sender   != nullptr);
    _ready = sender->ready();
}

TACPSOCCommand::~TACPSOCCommand()
{
    addEndTransaction();
}

void TACPSOCCommand::version()
{
    send(kVersionCommand, Arguments(), false, false);
}

void TACPSOCCommand::name()
{
    send(kGetNameCommand, Arguments(), false, false);
}

void TACPSOCCommand::uuid()
{
    send(kGetUUIDCommand, Arguments(), false, false);
}

void TACPSOCCommand::setPinState(uint16_t pin, bool state)
{
    Arguments args;
    args.push_back(state);
    args.push_back(static_cast<uint32_t>(pin));
    send(kSetPinCommand, args, false, false);
}

static constexpr uint16_t kMaxI2CPins{8};

void TACPSOCCommand::setAddressPinState(const qtac::ByteArray& i2cAddress, uint16_t pin, bool state)
{
    Arguments args;
    args.push_back(i2cAddress.toStdString());
    args.push_back(static_cast<uint32_t>(pin % kMaxI2CPins));
    args.push_back(state);
    send(kI2CWriteRegisterCommand, args, false, false);
}

void TACPSOCCommand::setName(const qtac::ByteArray& newName)
{
    Arguments args;
    args.push_back(newName.toStdString());
    send(kSetNameCommand, args, false, false);
}

void TACPSOCCommand::getResetCount()
{
    send(kGetResetCountCommand, Arguments(), false, false);
}

void TACPSOCCommand::clearResetCount()
{
    send(kClearResetCountCommand, Arguments(), false, false);
}

// Helper: format a byte value as "0xNN" hex string.
static qtac::ByteArray toHexByte(uint32_t value)
{
    std::ostringstream oss;
    oss << "0x" << std::uppercase << std::setfill('0') << std::setw(2) << std::hex << value;
    return qtac::ByteArray(oss.str().c_str());
}

void TACPSOCCommand::i2CReadRegister(uint32_t addr, uint32_t reg)
{
    if (addr > 0xff)
        throw std::out_of_range("Error: invalid address");
    if (reg > 0xff)
        throw std::out_of_range("Error: invalid register");

    const qtac::ByteArray addrStr = toHexByte(addr);
    const qtac::ByteArray regStr  = toHexByte(reg);

    Arguments args;
    args.push_back((addrStr + " " + regStr).toStdString());
    send(kI2CReadRegisterCommand, args, false, false);

    addDelay(500);

    args.clear();
    send(kI2CReadRegisterValueCommand, args, false, false);
}

void TACPSOCCommand::i2CWriteRegister(uint32_t addr, uint32_t reg, uint32_t data)
{
    if (addr > 0xff)
        throw std::out_of_range("Error: invalid address");
    if (reg > 0xff)
        throw std::out_of_range("Error: invalid register");
    if (data > 0xff)
        throw std::out_of_range("Error: invalid data");

    const qtac::ByteArray addrStr = toHexByte(addr);
    const qtac::ByteArray regStr  = toHexByte(reg);
    const qtac::ByteArray dataStr = toHexByte(data);

    Arguments args;
    args.push_back((addrStr + " " + regStr + " " + dataStr).toStdString());
    send(kI2CWriteRegisterCommand, args, false, false);
}

void TACPSOCCommand::platformID()
{
    send(kGetPlatformIDCommand, Arguments(), false, false);
}

void TACPSOCCommand::send(const qtac::ByteArray& command, const Arguments& arguments,
                           bool console, bool store)
{
    _sender->send(command, arguments, console, _receiver, store);
}

void TACPSOCCommand::addDelay(uint32_t delayInMilliSeconds)
{
    _sender->addDelay(delayInMilliSeconds, _receiver);
}

void TACPSOCCommand::addLogComment(const qtac::ByteArray& comment)
{
    _sender->addLogComment(comment);
}

void TACPSOCCommand::addEndTransaction()
{
    _sender->addEndTransaction(_receiver);
}

} // namespace qtac
