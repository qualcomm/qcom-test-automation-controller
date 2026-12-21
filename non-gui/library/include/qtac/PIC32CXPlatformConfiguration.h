// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#pragma once

#include <qtac/CommandGroup.h>
#include <qtac/Map.h>
#include <qtac/List.h>
#include <qtac/PinEntry.h>
#include <qtac/PinID.h>
#include <qtac/PlatformID.h>
#include <qtac/Point.h>
#include <qtac/String.h>
#include <qtac/StringUtilities.h>
#include <qtac/AlpacaScript.h>

#include <qtac/json_util.h>

#include <memory>

const PlatformID kMaxPIC32CXPlatformId{99999};

struct PIC32CXPinData
{
    PIC32CXPinData() = default;
    PIC32CXPinData(const PIC32CXPinData&) = default;
    PIC32CXPinData(PinID setPin)
    {
        _setPin = setPin;
        _hash   = PIC32CXPinData::makePIC32CXHash(setPin);
    }

    void clear() { *this = PIC32CXPinData(); }

    static HashType makePIC32CXHash(PinID setPin)
    {
        return strHash(qtac::String::number(static_cast<unsigned long long>(setPin)));
    }

    HashType        _hash{0};
    PinID           _setPin{static_cast<PinID>(-1)};
    bool            _enabled{false};
    qtac::String    _pinLabel;
    qtac::String    _pinTooltip;
    bool            _inverted{false};
    qtac::String    _pinCommand;
    CommandGroups   _commandGroup{eUnknownCommandGroup};
    qtac::Point     _cellLocation{-1, -1};
    qtac::String    _tabName{"General"};
};

using PIC32CXPinEntries = qtac::Map<HashType, PIC32CXPinData>;
using PIC32CXPinList    = qtac::List<PIC32CXPinData>;

class _PIC32CXPlatformConfiguration
{
public:
    _PIC32CXPlatformConfiguration();
    _PIC32CXPlatformConfiguration(const _PIC32CXPlatformConfiguration&) = delete;
    _PIC32CXPlatformConfiguration& operator=(const _PIC32CXPlatformConfiguration&) = delete;
    ~_PIC32CXPlatformConfiguration() = default;

    Pins getPins();

    PIC32CXPinList getAllPins();
    PIC32CXPinList getActivePins();

    bool getPinEnableState(PinID pinId) const;
    void setPinEnableState(HashType hash, bool newState);

    bool getPinInvertedState(PinID pinId) const;
    void setPinInvertedState(HashType hash, bool newState);

    qtac::String getPinLabel(PinID pinId) const;
    void setPinLabel(HashType hash, const qtac::String& pinLabel);

    qtac::String getPinTooltip(PinID pinId) const;
    void setPinTooltip(HashType hash, const qtac::String& pinTooltip);

    qtac::String getPinCommand(PinID pinId) const;
    void setPinCommand(HashType hash, const qtac::String& pinCommand);

    CommandGroups getPinGroup(PinID pinId) const;
    void setPinGroup(HashType hash, CommandGroups pinGroup);

    qtac::String getTabName(PinID pinId) const;
    void setTabName(HashType hash, const qtac::String& tabName);

    qtac::Point getPinCellLocation(PinID pinId) const;
    void setPinCellLocation(HashType hash, const qtac::Point& cellLocation);

    PinID bitFromSetPin(PinID setPin);

    void cascadeTabDelete(const qtac::String& tabName);
    void cascadeTabRename(const qtac::String& oldName, const qtac::String& newName);

    const qtac::ButtonEntries&   getButtons()   const { return _buttons;   }
    const qtac::VariableEntries& getVariables() const { return _variables; }
    const qtac::AlpacaScript&    getScript()    const { return _script;    }

    qtac::String modificationDate() const { return _modificationDate; }
    int          fileVersion()      const { return _fileVersion;      }

    void setVariableValue(const qtac::String& name, const qtac::Variant& value)
    {
        auto it = _variables.find(name);
        if (it != _variables.end()) it->second._defaultValue = value;
    }

    void loadDefaultScript(const qtac::String& scriptText);

    bool read(json_t& parentLevel);
    void write(json_t& parentLevel);

private:
    void initialize();

    PIC32CXPinEntries     _pinEntries;
    qtac::ButtonEntries   _buttons;
    qtac::VariableEntries _variables;
    qtac::AlpacaScript    _script;
    qtac::String          _modificationDate;
    int                   _fileVersion{0};
};

using PIC32CXPlatformConfiguration = std::shared_ptr<_PIC32CXPlatformConfiguration>;
