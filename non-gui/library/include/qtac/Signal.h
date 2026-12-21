// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free multi-subscriber signal template.
// Replaces Qt signals/slots for the qtac library.
//
// Usage:
//   qtac::Signal<int, bool> onFoo;
//
//   // Connect — returns an ID for later disconnect
//   int id = onFoo.connect([](int x, bool y) { ... });
//
//   // Lifetime-safe connect — auto-disconnects when owner is destroyed
//   int id = onFoo.connect(weakPtr, [](int x, bool y) { ... });
//
//   // Fire all live subscribers
//   onFoo(42, true);
//
//   // Disconnect one subscriber
//   onFoo.disconnect(id);

#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace qtac {

template<typename... Args>
class Signal
{
public:
    using Slot = std::function<void(Args...)>;

    // Connect a plain callable. Returns a connection ID for disconnect().
    int connect(Slot slot)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        const int id = ++_nextID;
        _slots.push_back({id, false, std::weak_ptr<void>(), std::move(slot)});
        return id;
    }

    // Lifetime-safe connect. The slot is silently dropped when the weak_ptr
    // expires, so no explicit disconnect is needed if the owner is destroyed.
    template<typename T>
    int connect(std::weak_ptr<T> weak, Slot slot)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        const int id = ++_nextID;
        // Wrap the slot: check the weak_ptr before calling.
        // C++11 compatible: use shared_ptr to capture the moved slot
        auto slotPtr = std::make_shared<Slot>(std::move(slot));
        auto guard = [weak, slotPtr](Args... args) {
            if (!weak.expired())
                (*slotPtr)(std::forward<Args>(args)...);
        };
        _slots.push_back({id, true, weak, std::move(guard)});
        return id;
    }

    // Disconnect a previously connected slot by its ID.
    void disconnect(int id)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _slots.erase(
            std::remove_if(_slots.begin(), _slots.end(),
                           [id](const Entry& e) { return e.id == id; }),
            _slots.end());
    }

    // Fire all live subscribers.
    void operator()(Args... args) const
    {
        std::vector<Entry> snapshot;
        {
            std::lock_guard<std::mutex> lock(_mutex);
            snapshot = _slots;
        }

        for (const Entry& e : snapshot)
        {
            // If this was a weak_ptr connection and the owner has gone away,
            // skip it — the next fire will prune it.
            if (e.hasWeak && e.weak.expired())
                continue;
            e.slot(std::forward<Args>(args)...);
        }

        // Prune dead weak_ptr connections.
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _slots.erase(
                std::remove_if(_slots.begin(), _slots.end(),
                               [](const Entry& e) {
                                   return e.hasWeak && e.weak.expired();
                               }),
                _slots.end());
        }
    }

    // Returns true if at least one subscriber is connected.
    explicit operator bool() const
    {
        std::lock_guard<std::mutex> lock(_mutex);
        return !_slots.empty();
    }

private:
    struct Entry
    {
        int                    id;
        bool                   hasWeak;  // true for lifetime-safe connections
        std::weak_ptr<void>    weak;
        Slot                   slot;
    };

    mutable std::mutex   _mutex;
    mutable std::vector<Entry> _slots;
    int                  _nextID{0};
};

} // namespace qtac
