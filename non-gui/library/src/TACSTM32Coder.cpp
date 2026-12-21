// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Coder from qcommon-console.

#include <qtac/TACSTM32Coder.h>
#include <qtac/TACCommandHashes.h>

namespace {
const uint8_t kCommandGpioSet{0x01};
const int     kReportPayloadSize{32};
} // namespace

namespace qtac {

TACSTM32Coder::TACSTM32Coder()  = default;
TACSTM32Coder::~TACSTM32Coder() = default;

void TACSTM32Coder::reset()
{
    FrameCoder::reset();
    _gpioState = 0;
}

void TACSTM32Coder::decode(const qtac::ByteArray& /*decodeMe*/)
{
    // BugHopper V2 has no framed protocol to decode responses from.
}

qtac::ByteArray TACSTM32Coder::encode(const qtac::ByteArray& encodeMe,
                                       const Arguments& arguments)
{
    qtac::ByteArray result;

    if (arrayHash(encodeMe) == kSetPinCommandHash)
    {
        if (arguments.size() >= 2)
        {
            const bool     state  = arguments.at(0).asBool();
            const uint16_t pin    = static_cast<uint16_t>(arguments.at(1).asUInt32());
            const uint8_t  pinBit = static_cast<uint8_t>(1u << pin);

            _gpioState = state ? (_gpioState | pinBit) : (_gpioState & ~pinBit);

            // 33-byte HID report: result[0] = 0 (report ID), [1] = cmd, [2] = state, [3] = pin
            result = qtac::ByteArray(kReportPayloadSize + 1, char(0));
            result[1] = static_cast<char>(kCommandGpioSet);
            result[2] = static_cast<char>(_gpioState);
            result[3] = static_cast<char>(pinBit);
        }
    }

    return result;
}

} // namespace qtac
