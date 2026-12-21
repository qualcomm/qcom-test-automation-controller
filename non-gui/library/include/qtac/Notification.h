// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of upstream Notification class.
// Uses std::chrono::system_clock instead of QDateTime.
// NotificationLevel is declared in TACDriveThread.h.

#pragma once

#include <qtac/String.h>
#include <qtac/TACDriveThread.h>

#include <chrono>
#include <cstdint>

// -----------------------------------------------------------------------
// Notification
//
// Immutable value type carrying a message, severity level, identifier,
// timestamp, and occurrence count.  Mirrors the upstream Notification
// class but replaces QDateTime with std::chrono::system_clock.
// -----------------------------------------------------------------------

namespace qtac {

struct Notification
{
    using Clock     = std::chrono::system_clock;
    using TimePoint = std::chrono::time_point<Clock>;

    Notification() = default;

    Notification(const qtac::String& message, NotificationLevel level, uint64_t id = 0)
        : _message(message)
        , _level(level)
        , _id(id)
        , _timestamp(Clock::now())
        , _occurrenceCount(1)
    {}

    qtac::String      getMessage()         const { return _message;         }
    NotificationLevel getLevel()           const { return _level;           }
    uint64_t          getId()              const { return _id;              }
    TimePoint         getTimestamp()       const { return _timestamp;       }
    uint32_t          getOccurrenceCount() const { return _occurrenceCount; }

    // Increment the occurrence counter and refresh the timestamp.
    void addOccurrence()
    {
        ++_occurrenceCount;
        _timestamp = Clock::now();
    }

private:
    qtac::String      _message;
    NotificationLevel _level{NotificationLevel::Info};
    uint64_t          _id{0};
    TimePoint         _timestamp;
    uint32_t          _occurrenceCount{0};
};

} // namespace qtac
