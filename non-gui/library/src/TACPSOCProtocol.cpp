// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#include <qtac/TACPSOCProtocol.h>
#include <qtac/TACPSOCCoder.h>
#include <qtac/TACDriveThread.h>
#include <qtac/StringUtilities.h>
#include <qtac/TACPSOCLegacyCommands.h>

#include <cassert>
#include <chrono>

namespace qtac {

static uint64_t tickCount()
{
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

// Prompt string recognised in frameComplete().
static const qtac::ByteArray kCommand              {"CMD >> "};
static const qtac::ByteArray kCommandNotRecognized {"CMD: Command not recognized."};

TACPSOCProtocol::TACPSOCProtocol()
{
    setFrameCoder(new TACPSOCCoder);
}

TACPSOCProtocol::~TACPSOCProtocol()
{
    delete _frameCoder;
    _frameCoder = nullptr;
}

void TACPSOCProtocol::setTACDriveTrain(TACDriveThread* tacDriveTrain)
{
    assert(tacDriveTrain != nullptr);
    _tacDriveTrain = tacDriveTrain;
}

void TACPSOCProtocol::setLegacyCommands(PSOCLegacyCommands* legacyCommands)
{
    if (_frameCoder)
        static_cast<TACPSOCCoder*>(_frameCoder)->setLegacyCommands(legacyCommands);
}

uint32_t TACPSOCProtocol::sendCommand(const qtac::ByteArray& command,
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

void TACPSOCProtocol::endTransaction(ReceiveInterface* receiveInterface)
{
    ProtocolInterface::queueEndTransaction(receiveInterface);
}

void TACPSOCProtocol::sendHelpCommand()
{
}

void TACPSOCProtocol::receive(FramePackage& framePackage)
{
    _tacDriveTrain->receive(framePackage);
}

void TACPSOCProtocol::idle()
{
}

// -----------------------------------------------------------------------
// frameComplete
//
// Called by the coder for each decoded token.  Non-prompt, non-empty lines
// are accumulated in _responseLines.  The empty-string sentinel triggers
// the commit: populate the pending frame package, validate it ("ok" last
// line, case-insensitive), and route it to the drive thread.
// -----------------------------------------------------------------------
void TACPSOCProtocol::frameComplete(const qtac::ByteArray& completedFrame)
{
    if (!completedFrame.isEmpty())
    {
        // Skip the prompt line itself; keep all other lines.
        if (!completedFrame.contains(kCommand))
            _responseLines.push_back(completedFrame);
    }
    else
    {
        // Sentinel — commit the packet.
        FramePackage& fp = pendingFramePackage();
        if (fp)
        {
            fp->responses = _responseLines;

            // Valid if the last non-empty line is "ok" (case-insensitive).
            fp->valid = false;
            if (!_responseLines.empty())
                fp->valid = (_responseLines.back().trimmed().toLower() == "ok");

            if (fp->receiveInterface)
                fp->receiveInterface->receive(fp);
            else
                _tacDriveTrain->receive(fp);
        }

        clearPendingFrame();
        _responseLines.clear();
    }
}

void TACPSOCProtocol::badFrame(const qtac::ByteArray& /*completedFrame*/)
{
}

} // namespace qtac
