// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy

#include <qtac/TACPIC32CXCommand.h>
#include <qtac/ReceiveInterface.h>
#include <qtac/SendInterface.h>

#include <cassert>

// PIC32CX command string constants
static const qtac::ByteArray kVersionCommand              {"Version"};
static const qtac::ByteArray kGetNameCommand              {"Get Name"};
static const qtac::ByteArray kGetUUIDCommand              {"Get UUID"};
static const qtac::ByteArray kSetNameCommand              {"Set Name"};
static const qtac::ByteArray kPIC32CXPlatformIDCommand    {"*IDN?"};
static const qtac::ByteArray kPIC32CXSetPinCommand        {"CONF:DIG:ON"};
static const qtac::ByteArray kPIC32CXClearBufferCommand   {"echo 1"};

namespace qtac {

TACPIC32CXCommand::TACPIC32CXCommand(SendInterface* sender, ReceiveInterface* receiver)
    : _receiver(receiver)
    , _sender(sender)
    , _ready(false)
{
    assert(_receiver != nullptr);
    assert(_sender   != nullptr);
    _ready = sender->ready();
}

TACPIC32CXCommand::~TACPIC32CXCommand()
{
    addEndTransaction();
}

void TACPIC32CXCommand::version()
{
    send(kVersionCommand, Arguments(), false, false);
}

void TACPIC32CXCommand::name()
{
    send(kGetNameCommand, Arguments(), false, false);
}

void TACPIC32CXCommand::uuid()
{
    send(kGetUUIDCommand, Arguments(), false, false);
}

void TACPIC32CXCommand::setPinState(uint16_t pin, bool state)
{
    Arguments args;
    args.push_back(state);
    args.push_back(static_cast<uint32_t>(pin));
    send(kPIC32CXSetPinCommand, args, false, false);
}

void TACPIC32CXCommand::setName(const qtac::ByteArray& newName)
{
    Arguments args;
    args.push_back(newName.toStdString());
    send(kSetNameCommand, args, false, false);
}

void TACPIC32CXCommand::platformID()
{
    send(kPIC32CXPlatformIDCommand, Arguments(), false, false);
}

void TACPIC32CXCommand::clearBuffer()
{
    send(kPIC32CXClearBufferCommand, Arguments(), false, false);
}

void TACPIC32CXCommand::send(const qtac::ByteArray& command, const Arguments& arguments,
                              bool console, bool store)
{
    _sender->send(command, arguments, console, _receiver, store);
}

void TACPIC32CXCommand::addDelay(uint32_t delayInMilliSeconds)
{
    _sender->addDelay(delayInMilliSeconds, _receiver);
}

void TACPIC32CXCommand::addLogComment(const qtac::ByteArray& comment)
{
    _sender->addLogComment(comment);
}

void TACPIC32CXCommand::addEndTransaction()
{
    _sender->addEndTransaction(_receiver);
}

} // namespace qtac
