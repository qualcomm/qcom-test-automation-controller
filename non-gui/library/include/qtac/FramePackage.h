// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of FramePackage.h from qcommon-console.

#pragma once

#include <qtac/ByteArray.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace qtac {

class ReceiveInterface;

// Heterogeneous argument — mirrors the QList<QVariant> usage: bool, uint32, or string.
struct Argument
{
    enum class Kind { Bool, UInt32, String };

    // Implicit constructors so existing push_back(bool/uint32_t/string) calls compile unchanged.
    Argument(bool v)               : _kind(Kind::Bool),   _b(v) {}
    Argument(uint32_t v)           : _kind(Kind::UInt32), _u(v) {}
    Argument(const std::string& v) : _kind(Kind::String), _s(v) {}

    Kind               kind()     const { return _kind; }
    bool               asBool()   const { return _b; }
    uint32_t           asUInt32() const { return _u; }
    const std::string& asString() const { return _s; }

private:
    Kind        _kind;
    bool        _b  = false;
    uint32_t    _u  = 0;
    std::string _s;
};

using Arguments = std::vector<Argument>;class FramePackageData
{
public:
    FramePackageData()  = default;
    ~FramePackageData() = default;

    // Non-copyable; always used through shared_ptr.
    FramePackageData(const FramePackageData&)            = delete;
    FramePackageData& operator=(const FramePackageData&) = delete;

    qtac::ByteArray              lastError;
    qtac::ByteArray              request;
    uint32_t                     requestHash{0};
    Arguments                    arguments;
    qtac::ByteArray              synonym;
    qtac::ByteArray              codedRequest;
    std::vector<qtac::ByteArray> responses;
    uint32_t                     packetID{0};
    qtac::ByteArray              comment;

    bool                    endTransaction{false};
    bool                    valid{true};
    bool                    console{false};
    bool                    shouldStore{false};
    ReceiveInterface*       receiveInterface{nullptr};
    uint64_t                tickcount{0};
    uint32_t                delayInMilliSeconds{0};
};

using FramePackage     = std::shared_ptr<FramePackageData>;
using FramePackageList = std::vector<FramePackage>;

inline FramePackage makeFramePackage()
{
    return std::make_shared<FramePackageData>();
}

} // namespace qtac
