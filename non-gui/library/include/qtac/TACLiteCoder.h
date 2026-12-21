// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACLiteCoder from qcommon-console.

#pragma once

#include <qtac/FrameCoder.h>

namespace qtac {

// -----------------------------------------------------------------------
// TACLiteCoder
//
// Encode/decode for the FTDI TAC Lite hardware.
// decode() is a no-op (the FTDI chipset is write-only for pin control).
// encode() translates a command + arguments into the pin number that the
// FTDIChipset::write() call expects.
// -----------------------------------------------------------------------
class TACLiteCoder : public FrameCoder
{
public:
    TACLiteCoder();
    ~TACLiteCoder() override;

    TACLiteCoder(const TACLiteCoder&)            = delete;
    TACLiteCoder& operator=(const TACLiteCoder&) = delete;

    void        reset()                                                  override;
    void            decode(const qtac::ByteArray& decodeMe)                                    override;
    qtac::ByteArray encode(const qtac::ByteArray& encodeMe, const Arguments& arguments) override;

private:
    qtac::ByteArray _receiveBuffer;
};

} // namespace qtac
