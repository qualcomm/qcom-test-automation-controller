// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of STM32PlatformConfiguration from qcommon-console.

#pragma once

#include <qtac/STM32PinData.h>
#include <qtac/AlpacaScript.h>
#include <qtac/PinEntry.h>
#include <qtac/PlatformID.h>

#include <memory>

// -----------------------------------------------------------------------
// _STM32PlatformConfiguration
//
// Holds the hardcoded pin configuration for the BugHopper V2 (STM32).
// Config is never read from a tcnf file — all data is hardcoded in
// initialize().
// -----------------------------------------------------------------------
class _STM32PlatformConfiguration
{
public:
    _STM32PlatformConfiguration();
    _STM32PlatformConfiguration(const _STM32PlatformConfiguration&) = delete;
    _STM32PlatformConfiguration& operator=(const _STM32PlatformConfiguration&) = delete;
    ~_STM32PlatformConfiguration() = default;

    void initialize();

    STM32PinData getPinData(PinID pin);

    STM32PinList getAllPins() const;
    STM32PinList getActivePins() const;

    Pins getPins();

    bool getPinEnableState(PinID pin) const;
    bool getPinInvertedState(PinID pin) const;

    qtac::String getPinLabel(PinID pin) const;
    qtac::String getPinTooltip(PinID pin) const;
    qtac::String getPinCommand(PinID pin) const;
    CommandGroups getPinGroup(PinID pin) const;
    qtac::String getTabName(PinID pin) const;
    qtac::Point  getPinCellLocation(PinID pin) const;

    const qtac::ButtonEntries&   getButtons()   const { return _buttons;   }
    const qtac::VariableEntries& getVariables() const { return _variables; }
    const qtac::AlpacaScript&    getScript()    const { return _script;    }

private:
    STM32PinEntries       _pinEntries;
    qtac::ButtonEntries   _buttons;
    qtac::VariableEntries _variables;
    qtac::AlpacaScript    _script;
};

using STM32PlatformConfiguration = std::shared_ptr<_STM32PlatformConfiguration>;
