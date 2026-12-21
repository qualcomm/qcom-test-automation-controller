// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy

#ifndef QTAC_PINENTRY_H
#define QTAC_PINENTRY_H

#include <qtac/CommandGroup.h>
#include <qtac/PinID.h>
#include <qtac/String.h>
#include <qtac/List.h>
#include <qtac/Point.h>
#include <qtac/StringUtilities.h>

struct PinEntry
{
	PinID           _pin{0};
	bool            _enabled{false};
	HashType        _hash{0};
	qtac::String    _pinLabel;
	qtac::String    _pinTooltip;
	bool            _initialValue{false};
	int             _initializationPriority{0};
	bool            _inverted{false};
	qtac::String    _pinCommand;
	CommandGroups   _commandGroup{eUnknownCommandGroup};
	qtac::Point     _cellLocation{-1, -1};
	qtac::String    _tabName{"General"};
};

using Pins = qtac::List<PinEntry>;

#endif // QTAC_PINENTRY_H
