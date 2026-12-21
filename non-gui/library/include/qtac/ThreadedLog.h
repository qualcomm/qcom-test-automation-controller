// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of ThreadedLog from qcommon-console.
// QThread          -> std::thread (owned)
// QSharedPointer   -> std::shared_ptr
// QRecursiveMutex  -> std::recursive_mutex
// QString          -> qtac::ByteArray
// QStringList      -> std::vector<qtac::ByteArray>
// QFile            -> std::ofstream
// QDateTime        -> std::chrono + strftime

#pragma once

#include <qtac/ByteArray.h>

#include <atomic>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace qtac {

class _ThreadedLog;
using ThreadedLog = std::shared_ptr<_ThreadedLog>;

class _ThreadedLog
{
public:
    _ThreadedLog() = default;
    ~_ThreadedLog();

    static ThreadedLog      createThreadedLog();
    static qtac::ByteArray  createLogName(const qtac::ByteArray& prefix);

    void open(const qtac::ByteArray& filePath);
    bool isOpen();
    void close();

    qtac::ByteArray currentLogPath() const { return _currentLogPath; }

    void addLogEntry(const qtac::ByteArray& logEntry);

    void run();

private:
    std::atomic<bool>               _running{false};
    std::atomic<bool>               _starting{false};
    std::recursive_mutex            _mutex;
    std::vector<qtac::ByteArray>    _logEntries;
    qtac::ByteArray                 _currentLogPath;
    std::ofstream                   _logFile;
    std::thread                     _thread;
};

} // namespace qtac
