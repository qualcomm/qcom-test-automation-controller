// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#include <qtac/TACLiteCoder.h>
#include <qtac/TACCommandHashes.h>

#include <string>

namespace qtac {

TACLiteCoder::TACLiteCoder()  = default;
TACLiteCoder::~TACLiteCoder() = default;

void TACLiteCoder::reset()
{
    FrameCoder::reset();
}

void TACLiteCoder::decode(const qtac::ByteArray& /*decodeMe*/)
{
    // FTDI hardware is write-only for pin control — nothing to decode.
}

qtac::ByteArray TACLiteCoder::encode(const qtac::ByteArray& encodeMe, const Arguments& arguments)
{
    // The only command with a meaningful encode is SetPin:
    // arguments[1] holds the bus index (0-31) computed by getSetPinIndex().
    // We write it as a string so the run() loop can parse it with stoi() and
    // pass it directly to _FTDIChipset::write(pin, state).
    if (arrayHash(encodeMe) == kSetPinCommandHash)
    {
        if (arguments.size() >= 2)
        {
            const uint32_t pin = arguments.at(1).asUInt32();
            return qtac::ByteArray(std::to_string(pin));
        }
    }
    return qtac::ByteArray("Invalid");
}

} // namespace qtac
