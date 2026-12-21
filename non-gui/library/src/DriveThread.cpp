// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy

#include <qtac/DriveThread.h>
#include <qtac/ProtocolInterface.h>

namespace qtac {

std::atomic<int> DriveThread::_driveTrainIDs{1};

DriveThread::DriveThread()
{
    _driveTrainID = _driveTrainIDs.fetch_add(1);
}

DriveThread::~DriveThread()
{
    if (_thread.joinable())
        _thread.join();
}

void DriveThread::requestStop()
{
    stopRunning();
    // Skip queued delays so the drive-thread loop drains quickly after stop.
    if (_protocolInterface != nullptr)
        _protocolInterface->setSkipDelays(true);
}


void DriveThread::shutDown()
{
    requestStop();

    // If called from within the drive thread's own run() (e.g. via a direct
    // signal connection), joining would deadlock. The thread will join in
    // the destructor.
    if (_thread.get_id() == std::this_thread::get_id())
        return;

    if (_thread.joinable())
        _thread.join();
}

void DriveThread::addDelay(uint32_t delayInMilliSeconds, ReceiveInterface* receiveInterface)
{
    if (_protocolInterface != nullptr)
        _protocolInterface->queueDelay(delayInMilliSeconds, receiveInterface);
}

void DriveThread::addLogComment(const qtac::ByteArray& comment)
{
    if (_protocolInterface != nullptr)
        _protocolInterface->queueLogComment(comment);
}

void DriveThread::addEndTransaction(ReceiveInterface* receiveInterface)
{
    if (_protocolInterface != nullptr)
        _protocolInterface->queueEndTransaction(receiveInterface);
}

void DriveThread::setProtocolInterface(ProtocolInterface* protocolInterface)
{
    _protocolInterface = protocolInterface;
}

} // namespace qtac
