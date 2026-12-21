// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of ReceiveInterface.h from qcommon-console.

#pragma once

#include <qtac/FramePackage.h>

namespace qtac {

class ReceiveInterface
{
public:
    ReceiveInterface()          = default;
    virtual ~ReceiveInterface() = default;

    virtual void receive(FramePackage& framePackage) = 0;
};

} // namespace qtac
