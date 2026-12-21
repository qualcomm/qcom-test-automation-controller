// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Protocol from qcommon-console.

#include <qtac/TACSTM32Protocol.h>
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

TACSTM32Protocol::TACSTM32Protocol()
{
    setFrameCoder(new TACSTM32Coder);
}

TACSTM32Protocol::~TACSTM32Protocol()
{
    delete _frameCoder;
    _frameCoder = nullptr;
}

void TACSTM32Protocol::setTACDriveTrain(TACDriveThread* tacDriveTrain)
{
    assert(tacDriveTrain != nullptr);
    _tacDriveTrain = tacDriveTrain;
}

uint32_t TACSTM32Protocol::sendCommand(const qtac::ByteArray& command,
                                        const Arguments& arguments,
                                        bool console,
                                        ReceiveInterface* receiveInterface,
                                        bool shouldStore)
{
    if (command.isEmpty())
        return kBadQueueValue;

    const uint32_t result = getNextSendID();

    FramePackage fp = makeFramePackage();
    fp->packetID         = result;
    fp->request          = command;
    fp->arguments        = arguments;
    fp->requestHash      = arrayHash(command);
    fp->console          = console;
    fp->shouldStore      = shouldStore;
    fp->tickcount        = tickCount();
    fp->receiveInterface = receiveInterface;

    if (_frameCoder)
        fp->codedRequest = _frameCoder->encode(command, arguments);
    else
        fp->codedRequest = command;

    ProtocolInterface::queueCommand(fp);
    return result;
}

void TACSTM32Protocol::endTransaction(ReceiveInterface* receiveInterface)
{
    ProtocolInterface::queueEndTransaction(receiveInterface);
}

void TACSTM32Protocol::receive(FramePackage& framePackage)
{
    _tacDriveTrain->receive(framePackage);
}

void TACSTM32Protocol::idle()
{
}

void TACSTM32Protocol::frameComplete(const qtac::ByteArray& /*completedFrame*/)
{
    clearPendingFrame();
}

void TACSTM32Protocol::badFrame(const qtac::ByteArray& /*completedFrame*/)
{
}

} // namespace qtac
