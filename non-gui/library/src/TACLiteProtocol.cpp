// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#include <qtac/TACLiteProtocol.h>
#include <qtac/TACLiteCoder.h>
#include <qtac/TACDriveThread.h>
#include <qtac/StringUtilities.h>

#include <chrono>
#include <cassert>

namespace qtac {

static uint64_t tickCount()
{
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

TACLiteProtocol::TACLiteProtocol()
{
    setFrameCoder(new TACLiteCoder);
}

TACLiteProtocol::~TACLiteProtocol()
{
    delete _frameCoder;
    _frameCoder = nullptr;
}

void TACLiteProtocol::setTACDriveTrain(TACDriveThread* tacDriveTrain)
{
    assert(tacDriveTrain != nullptr);
    _tacDriveTrain = tacDriveTrain;
}

uint32_t TACLiteProtocol::sendCommand(const qtac::ByteArray& command,
                                       const Arguments& arguments,
                                       bool console,
                                       ReceiveInterface* receiveInterface,
                                       bool shouldStore)
{
    if (command.isEmpty())
        return kBadQueueValue;

    const uint32_t result = getNextSendID();

    FramePackage framePackage = makeFramePackage();
    framePackage->packetID         = result;
    framePackage->request          = command;
    framePackage->arguments        = arguments;
    framePackage->requestHash      = arrayHash(command);
    framePackage->console          = console;
    framePackage->shouldStore      = shouldStore;
    framePackage->tickcount        = tickCount();
    framePackage->receiveInterface = receiveInterface;

    if (_frameCoder)
        framePackage->codedRequest = _frameCoder->encode(command, arguments);
    else
        framePackage->codedRequest = command;

    ProtocolInterface::queueCommand(framePackage);
    return result;
}

void TACLiteProtocol::endTransaction(ReceiveInterface* receiveInterface)
{
    ProtocolInterface::queueEndTransaction(receiveInterface);
}

void TACLiteProtocol::sendHelpCommand()
{
}

void TACLiteProtocol::receive(FramePackage& framePackage)
{
    _tacDriveTrain->receive(framePackage);
}

void TACLiteProtocol::idle()
{
}

void TACLiteProtocol::frameComplete(const qtac::ByteArray& /*completedFrame*/)
{
    clearPendingFrame();
}

void TACLiteProtocol::badFrame(const qtac::ByteArray& /*completedFrame*/)
{
}

} // namespace qtac
