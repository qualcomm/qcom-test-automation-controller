// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy

#include <qtac/TACPIC32CXCoder.h>
#include <qtac/TACCommandHashes.h>
#include <qtac/StringUtilities.h>


// PIC32CX firmware prompt / error strings.
static const qtac::ByteArray kPIC32CXCommandError          {"Error!!! port >"};
static const qtac::ByteArray kPIC32CXCommandNotRecognized  {"*** Command Processor: unknown command. ***"};

namespace qtac {

TACPIC32CXCoder::TACPIC32CXCoder()  = default;
TACPIC32CXCoder::~TACPIC32CXCoder() = default;

void TACPIC32CXCoder::reset()
{
    _receiveBuffer.clear();
    FrameCoder::reset();
}

// -----------------------------------------------------------------------
// decode
//
// Mirrors the original Qt logic:
//   • If the buffer starts with the error prompt or contains "unknown command"
//     → send empty sentinel immediately (bad frame).
//   • Else if the buffer exceeds kValidPIC32CXResponseSize
//     → split on \r\n, deliver frames[1] as the response line, then send
//       the empty sentinel to commit.
//   • Otherwise → send empty sentinel (no data yet / ignore).
// In all cases the receive buffer is cleared afterward.
// -----------------------------------------------------------------------
void TACPIC32CXCoder::decode(const qtac::ByteArray& decodeMe)
{
    _receiveBuffer += decodeMe;

    if (_receiveBuffer.startsWith(kPIC32CXCommandError) ||
        _receiveBuffer.contains(kPIC32CXCommandNotRecognized))
    {
        if (_frameFunction)
            _frameFunction(qtac::ByteArray(), _protocolInterface);
        _receiveBuffer.clear();
        return;
    }

    if (static_cast<size_t>(_receiveBuffer.size()) > kValidPIC32CXResponseSize)
    {
        // Split on \r\n, skip empty tokens — mirrors Qt::SkipEmptyParts.
        static const qtac::ByteArray kDelimiter{"\r\n"};
        std::vector<qtac::ByteArray> frames;
        {
            const std::string buf   = _receiveBuffer.toStdString();
            const std::string delim = kDelimiter.toStdString();
            std::string::size_type start = 0;
            while (start < buf.size())
            {
                auto end = buf.find(delim, start);
                if (end == std::string::npos)
                {
                    const std::string tok = buf.substr(start);
                    if (!tok.empty()) frames.push_back(qtac::ByteArray(tok));
                    break;
                }
                const std::string tok = buf.substr(start, end - start);
                if (!tok.empty()) frames.push_back(qtac::ByteArray(tok));
                start = end + delim.size();
            }
        }

        // Deliver frames[1] (index 1) if it exists, matching original `frames[1].toLatin1()`.
        if (frames.size() > 1 && _frameFunction)
            _frameFunction(frames[1], _protocolInterface);

        if (_frameFunction)
            _frameFunction(qtac::ByteArray(), _protocolInterface);

        _receiveBuffer.clear();
        return;
    }

    // Buffer not yet complete — send empty sentinel and clear.
    if (_frameFunction)
        _frameFunction(qtac::ByteArray(), _protocolInterface);
    _receiveBuffer.clear();
}

// -----------------------------------------------------------------------
// encode
//
// Only kPIC32CXSetPinCommandHash has a special encoding:
//   CONF:DIG:ON <1|0> (@<pin>)
// where the pin string is zero-padded to at least 3 chars to handle
// "port 0" pins (original: prepend '0' if size < 3).
// All other commands get a trailing '\n'.
// -----------------------------------------------------------------------
qtac::ByteArray TACPIC32CXCoder::encode(const qtac::ByteArray& encodeMe, const Arguments& arguments)
{
    qtac::ByteArray result = encodeMe;

    if (arrayHash(encodeMe) == kPIC32CXSetPinCommandHash)
    {
        if (arguments.size() == 2)
        {
            std::string pinStr = std::to_string(arguments.at(1).asUInt32());

            // Zero-pad to at least 3 digits (matches original firmware expectation).
            while (pinStr.size() < 3)
                pinStr = "0" + pinStr;

            const qtac::ByteArray stateStr = argumentToBoolString(arguments.at(0));
            result = encodeMe + " " + stateStr + " (@" + pinStr.c_str() + ")";
        }
    }

    if (result.isEmpty() || result[result.size() - 1] != '\n')
        result += '\n';

    return result;
}

} // namespace qtac
