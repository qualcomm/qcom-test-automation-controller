// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of DriveThread from qcommon-console.
// Replaces QThread inheritance with an owned std::thread.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/SendInterface.h>

#include <atomic>
#include <map>
#include <mutex>
#include <thread>

namespace qtac {

class ProtocolInterface;

class DriveThread : public SendInterface
{
public:
    DriveThread();
    virtual ~DriveThread();

    // Returns true while the drive thread's run() loop is active.
    bool weAreRunning()
    {
        std::lock_guard<std::mutex> lock(_runningMutex);
        return _running;
    }

    // Spin up the std::thread that executes run().
    void start()
    {
        _thread = std::thread([this] { run(); });
    }

    // True if the underlying thread is joinable (i.e. started and not yet joined).
    bool isRunning() const { return _thread.joinable(); }

    // Signal the thread to stop and skip any pending delays, without waiting
    // for the thread to exit. Use shutDown() to also join the thread.
    virtual void requestStop();

    // Signal stop and block until the thread exits.
    void shutDown();

    std::thread::id threadId() const { return _thread.get_id(); }

    // Block until the drive thread exits.  Caller must have already called
    // stopRunning() (or shutDown()) to signal the thread to stop.
    // Use this instead of relying on ~DriveThread() to join, so the join
    // happens before any derived-class destructors run and free resources
    // (e.g. _serialPort) that the thread may still be accessing.
    void joinThread()
    {
        if (_thread.joinable())
            _thread.join();
    }

    // Detach rather than join — use only when the drive thread calls close() from
    // within run() itself, where a join would deadlock.
    void detachThread()
    {
        if (_thread.joinable())
            _thread.detach();
    }

    qtac::ByteArray name() const { return _driveTrainName; }
    int             id()   const { return _driveTrainID; }

    qtac::ByteArray lastErrorMessage()
    {
        std::lock_guard<std::mutex> lock(_runningMutex);
        qtac::ByteArray result = _lastErrorMessage;
        _lastErrorMessage.clear();
        return result;
    }

    void setProtocolInterface(ProtocolInterface* protocolInterface);

    virtual void run() = 0;

    // SendInterface
    virtual uint32_t send(const qtac::ByteArray& sendMe, const Arguments& arguments, bool command,
                          ReceiveInterface* receiveInterface, bool store = true) = 0;
    virtual void addDelay(uint32_t delayInMilliSeconds, ReceiveInterface* receiveInterface) override;
    virtual void addLogComment(const qtac::ByteArray& comment) override;
    virtual void addEndTransaction(ReceiveInterface* receiveInterface) override;

    // Clears the running flag; returns the previous value.
    // Public so concrete drive threads can call it from within run() during
    // self-initiated shutdown before detachThread().
    bool stopRunning()
    {
        std::lock_guard<std::mutex> lock(_runningMutex);
        bool result = _running;
        _running    = false;
        return result;
    }

protected:
    void startRunning()
    {
        std::lock_guard<std::mutex> lock(_runningMutex);
        _running = true;
    }

    static std::atomic<int> _driveTrainIDs;

    int                     _driveTrainID{0};
    ProtocolInterface*      _protocolInterface{nullptr};
    qtac::ByteArray         _driveTrainName{"<unnamed>"};
    qtac::ByteArray         _lastErrorMessage;
    std::thread             _thread;

private:
    std::mutex  _runningMutex;
    bool        _running{false};
};

using DriveTrains = std::map<int, DriveThread*>;

} // namespace qtac
