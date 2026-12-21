// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy

#include <qtac/FrameCoder.h>

namespace qtac {

void FrameCoder::reset()
{
    _frame.clear();
}

void FrameCoder::decode(const qtac::ByteArray& decodeMe)
{
    _frameFunction(decodeMe, _protocolInterface);
}

qtac::ByteArray FrameCoder::encode(const qtac::ByteArray& encodeMe, const Arguments& /*arguments*/)
{
    return encodeMe;
}

qtac::ByteArray FrameCoder::argumentToBoolString(const Argument& arg) const
{
    return arg.asBool() ? "1" : "0";
}

void FrameCoder::setupCallbackFunctions(ProtocolInterface*  protocolInterface,
                                        FrameCompleteFunc   frameFunc,
                                        BadFrameFunc        badFrameFunc)
{
    _protocolInterface  = protocolInterface;
    _frameFunction      = frameFunc;
    _badFrameFunction   = badFrameFunc;
}

} // namespace qtac
