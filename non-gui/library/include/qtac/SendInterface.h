// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of SendInterface.h from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/FramePackage.h>
#include <qtac/ReceiveInterface.h>

#include <cstdint>

namespace qtac {

class SendInterface
{
public:
    SendInterface()          = default;
    virtual ~SendInterface() = default;

    virtual bool     ready() = 0;
    virtual uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments, bool command,
                          ReceiveInterface* receiveInterface, bool store = true) = 0;
    virtual void     addDelay(uint32_t delayInMilliSeconds, ReceiveInterface* receiveInterface) = 0;
    virtual void     addLogComment(const qtac::ByteArray& comment) = 0;
    virtual void     addEndTransaction(ReceiveInterface* receiveInterface) = 0;
};

} // namespace qtac
