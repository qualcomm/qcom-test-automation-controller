// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of STM32PinData.h from qcommon-console.

#pragma once

#include <qtac/CommandGroup.h>
#include <qtac/Map.h>
#include <qtac/List.h>
#include <qtac/PinID.h>
#include <qtac/Point.h>
#include <qtac/String.h>
#include <qtac/StringUtilities.h>

const int kMaxSTM32GpioIndex{3};

struct STM32PinData
{
    STM32PinData() = default;
    STM32PinData(const STM32PinData&) = default;
    STM32PinData(PinID pin)
    {
        _hash = STM32PinData::makeSTM32Hash(pin);
        _pin  = pin;
    }

    void clear() { *this = STM32PinData(); }

    static HashType makeSTM32Hash(PinID gpioIndex)
    {
        return strHash(qtac::String::number(static_cast<unsigned long long>(gpioIndex)));
    }

    HashType        _hash{0};
    PinID           _pin{static_cast<PinID>(-1)};
    bool            _enabled{false};
    bool            _inverted{false};
    qtac::String    _pinLabel;
    qtac::String    _pinTooltip;
    qtac::String    _pinCommand;
    CommandGroups   _commandGroup{eUnknownCommandGroup};
    qtac::Point     _cellLocation{-1, -1};
    qtac::String    _tabName{"General"};
};

using STM32PinEntries = qtac::Map<HashType, STM32PinData>;
using STM32PinList    = qtac::List<STM32PinData>;
