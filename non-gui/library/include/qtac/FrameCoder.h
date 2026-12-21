// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of FrameCoder.h from qcommon-console.
// QByteArray  -> qtac::ByteArray
// QPair       -> std::pair
// QList       -> std::vector
// Q_DISABLE_COPY -> explicitly deleted copy ctor/assignment
// QObject     -> removed

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>
#include <qtac/String.h>
#include <qtac/Variant.h>

#include <utility>
#include <vector>

namespace qtac {

class ProtocolInterface;

using ErrorParameter  = std::pair<qtac::String, qtac::Variant>;
using ErrorParameters = std::vector<ErrorParameter>;

using FrameCompleteFunc = void (*)(const qtac::ByteArray& completedFrame, ProtocolInterface* userData);
using BadFrameFunc      = void (*)(const qtac::ByteArray& completedFrame, ProtocolInterface* userData);

class FrameCoder
{
public:
    FrameCoder()          = default;
    virtual ~FrameCoder() = default;

    FrameCoder(const FrameCoder&)            = delete;
    FrameCoder& operator=(const FrameCoder&) = delete;

    virtual void reset();

    void setupCallbackFunctions(ProtocolInterface* userData,
                                FrameCompleteFunc  frameFunc,
                                BadFrameFunc       badFrameFunc);

    virtual void             decode(const qtac::ByteArray& decodeMe);
    virtual qtac::ByteArray  encode(const qtac::ByteArray& encodeMe, const Arguments& arguments);

protected:
    // Helper: returns "1" if the bool variant at the given argument index is true, else "0".
    // The variant must hold a bool; behaviour is undefined for other alternative types.
    qtac::ByteArray argumentToBoolString(const Argument& arg) const;

    qtac::ByteArray     _frame;
    ProtocolInterface*  _protocolInterface{nullptr};
    FrameCompleteFunc   _frameFunction{nullptr};
    BadFrameFunc        _badFrameFunction{nullptr};
};

} // namespace qtac
