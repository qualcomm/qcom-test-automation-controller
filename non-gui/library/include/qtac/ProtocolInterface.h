// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of ProtocolInterface.h from qcommon-console.
// QRecursiveMutex -> std::recursive_mutex
// QByteArray      -> qtac::ByteArray
// QDateTime       -> removed (unused in drive thread logic)
// Q_DECLARE_INTERFACE / QObject -> removed

#pragma once

#include <qtac/FrameCoder.h>
#include <qtac/FramePackage.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace qtac {

constexpr uint32_t kBadQueueValue = 0xFFFFFFFF;

class ProtocolInterface
{
public:
    ProtocolInterface()          = default;
    virtual ~ProtocolInterface();

    void setFrameCoder(FrameCoder* frameCoder);

    // Outgoing data
    void clearPendingFrame();
    FramePackage& pendingFramePackage();

    void queueCommand(const FramePackage& framePackage);
    void queueDelay(uint32_t delayInMilliSeconds, ReceiveInterface* receiveInterface = nullptr);
    void queueLogComment(const qtac::ByteArray& comment);
    void queueEndTransaction(ReceiveInterface* receiveInterface = nullptr);

    FramePackage getNextFramePackage();
    uint32_t     queueSize();

    // Incoming data
    bool handleReceivedData(const qtac::ByteArray& receivedData);

    // Timing hook — subclasses implement idle processing
    virtual void idle() = 0;

    void setTimeout(uint64_t timeout)
    {
        _timeout = (timeout < 750) ? _timeout : 750;
    }

    // When set, pending delays are skipped in 50 ms slices so a disconnect
    // ends promptly rather than waiting for the full script delay.
    void setSkipDelays(bool skip) { _skipDelays.store(skip); }

protected:
    std::atomic<bool> _skipDelays{false};
    FrameCoder* _frameCoder{nullptr};
    uint64_t    _timeout{750};

    static uint32_t _sendID;

    virtual void frameComplete(const qtac::ByteArray& completedFrame) = 0;
    virtual void badFrame(const qtac::ByteArray& completedFrame)      = 0;

    static void frameCompleteFunc(const qtac::ByteArray& completedFrame, ProtocolInterface* userData);
    static void badFrameFunc(const qtac::ByteArray& completedFrame,      ProtocolInterface* userData);

    uint32_t getNextSendID();

private:
    std::recursive_mutex _pendingFramePackageMutex;
    FramePackage         _pendingFramePackage;   // default-constructed shared_ptr is null

    std::recursive_mutex _outQueueMutex;
    FramePackageList     _outboundData;
};

} // namespace qtac
