// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy

#include <qtac/TACPIC32CXProtocol.h>
#include <qtac/TACPIC32CXCoder.h>
#include <qtac/TACDriveThread.h>
#include <qtac/StringUtilities.h>

#include <cassert>
#include <chrono>

namespace qtac {

static uint64_t tickCount()
{
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

TACPIC32CXProtocol::TACPIC32CXProtocol()
{
    setFrameCoder(new TACPIC32CXCoder);
}

TACPIC32CXProtocol::~TACPIC32CXProtocol()
{
    delete _frameCoder;
    _frameCoder = nullptr;
}

void TACPIC32CXProtocol::setTACDriveTrain(TACDriveThread* tacDriveTrain)
{
    assert(tacDriveTrain != nullptr);
    _tacDriveTrain = tacDriveTrain;
}

uint32_t TACPIC32CXProtocol::sendCommand(const qtac::ByteArray& command,
                                          const Arguments&   arguments,
                                          bool               console,
                                          ReceiveInterface*  receiveInterface,
                                          bool               shouldStore)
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

void TACPIC32CXProtocol::endTransaction(ReceiveInterface* receiveInterface)
{
    ProtocolInterface::queueEndTransaction(receiveInterface);
}

void TACPIC32CXProtocol::sendHelpCommand()
{
}

void TACPIC32CXProtocol::receive(FramePackage& framePackage)
{
    _tacDriveTrain->receive(framePackage);
}

void TACPIC32CXProtocol::idle()
{
}

// -----------------------------------------------------------------------
// frameComplete
//
// Non-empty tokens are accumulated; the empty-string sentinel triggers
// the commit.  All PIC32CX frames are considered valid (original comment:
// "Consider all pic32cx frames to be valid").
// -----------------------------------------------------------------------
void TACPIC32CXProtocol::frameComplete(const qtac::ByteArray& completedFrame)
{
    if (!completedFrame.isEmpty())
    {
        _responseLines.push_back(completedFrame);
    }
    else
    {
        FramePackage& fp = pendingFramePackage();
        if (fp)
        {
            fp->responses = _responseLines;
            fp->valid     = true;   // all PIC32CX frames considered valid

            if (fp->receiveInterface)
                fp->receiveInterface->receive(fp);
            else
                _tacDriveTrain->receive(fp);
        }

        clearPendingFrame();
        _responseLines.clear();
    }
}

void TACPIC32CXProtocol::badFrame(const qtac::ByteArray& /*completedFrame*/)
{
}

} // namespace qtac
