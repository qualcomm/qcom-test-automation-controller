// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson
// Qt-free reimplementation of TACPSOCCoder from qcommon-console.

#pragma once

#include <qtac/FrameCoder.h>

class PSOCLegacyCommands;

namespace qtac {

class TACPSOCCoder : public FrameCoder
{
public:
    TACPSOCCoder();
    ~TACPSOCCoder() override;

    TACPSOCCoder(const TACPSOCCoder&)            = delete;
    TACPSOCCoder& operator=(const TACPSOCCoder&) = delete;

    void setLegacyCommands(PSOCLegacyCommands* legacyCommands) { _legacyCommands = legacyCommands; }

    void            reset()                                                   override;
    void            decode(const qtac::ByteArray& decodeMe)                   override;
    qtac::ByteArray encode(const qtac::ByteArray& encodeMe,
                           const Arguments&       arguments)                  override;

private:
    qtac::ByteArray    _receiveBuffer;
    PSOCLegacyCommands* _legacyCommands{nullptr};
};

} // namespace qtac
