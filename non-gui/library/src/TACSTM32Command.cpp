// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Command from qcommon-console.

#include <qtac/TACSTM32Command.h>
#include <qtac/SendInterface.h>
#include <qtac/ReceiveInterface.h>

static const qtac::ByteArray kSetPinCommand{"SetPin"};

namespace qtac {

TACSTM32Command::TACSTM32Command(SendInterface* sender, ReceiveInterface* receiver)
    : _receiver(receiver)
    , _sender(sender)
    , _ready(sender->ready())
{
}

TACSTM32Command::~TACSTM32Command()
{
    addEndTransaction();
}

void TACSTM32Command::setPinState(uint16_t pin, bool state)
{
    Arguments args;
    args.push_back(state);
    args.push_back(static_cast<uint32_t>(pin));
    send(kSetPinCommand, args, false, false);
}

void TACSTM32Command::send(const qtac::ByteArray& command,
                            const Arguments& arguments,
                            bool console, bool store)
{
    _sender->send(command, arguments, console, _receiver, store);
}

void TACSTM32Command::addDelay(uint32_t delayInMilliSeconds)
{
    _sender->addDelay(delayInMilliSeconds, _receiver);
}

void TACSTM32Command::addLogComment(const qtac::ByteArray& comment)
{
    _sender->addLogComment(comment);
}

void TACSTM32Command::addEndTransaction()
{
    _sender->addEndTransaction(_receiver);
}

} // namespace qtac
