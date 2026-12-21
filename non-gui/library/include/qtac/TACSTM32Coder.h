// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of TACSTM32Coder from qcommon-console.

#pragma once

#include <qtac/FrameCoder.h>

#include <cstdint>

namespace qtac {

// -----------------------------------------------------------------------
// TACSTM32Coder
//
// Encoder for the STM32 HID (BugHopper V2) drive thread.
// decode() is a no-op — BugHopper V2 sends no responses.
// encode() builds a 33-byte HID report for the SetPin command.
// -----------------------------------------------------------------------
class TACSTM32Coder : public FrameCoder
{
public:
    TACSTM32Coder();
    ~TACSTM32Coder() override;

    TACSTM32Coder(const TACSTM32Coder&)            = delete;
    TACSTM32Coder& operator=(const TACSTM32Coder&) = delete;

    void            reset()                                                         override;
    void            decode(const qtac::ByteArray& decodeMe)                         override;
    qtac::ByteArray encode(const qtac::ByteArray& encodeMe, const Arguments& args)  override;

private:
    uint8_t _gpioState{0};
};

} // namespace qtac
