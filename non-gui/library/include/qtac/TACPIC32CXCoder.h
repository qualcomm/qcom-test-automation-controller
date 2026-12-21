// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Biswajit Roy
// Qt-free reimplementation of TACPIC32CXCoder from qcommon-console.

#pragma once

#include <qtac/FrameCoder.h>

namespace qtac {

// Threshold above which the buffer is considered a complete response.
static constexpr size_t kValidPIC32CXResponseSize = 40;

class TACPIC32CXCoder : public FrameCoder
{
public:
    TACPIC32CXCoder();
    ~TACPIC32CXCoder() override;

    TACPIC32CXCoder(const TACPIC32CXCoder&)            = delete;
    TACPIC32CXCoder& operator=(const TACPIC32CXCoder&) = delete;

    void            reset()                                                   override;
    void            decode(const qtac::ByteArray& decodeMe)                   override;
    qtac::ByteArray encode(const qtac::ByteArray& encodeMe,
                           const Arguments&       arguments)                  override;

private:
    qtac::ByteArray _receiveBuffer;
};

} // namespace qtac
