// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#ifndef QTAC_TACCOMMAND_H
#define QTAC_TACCOMMAND_H

#include <qtac/String.h>
#include <qtac/ByteArray.h>
#include <qtac/List.h>
#include <qtac/Map.h>
#include <qtac/PinID.h>

class TACCommand;

using TACCommands   = qtac::List<TACCommand>;
using TACCommandMap = qtac::Map<qtac::String, TACCommand>;

class TACCommand
{
public:
	TACCommand() = default;
	TACCommand(const TACCommand&) = default;
	TACCommand(TACCommand&&) = default;
	~TACCommand() = default;

	TACCommand& operator=(const TACCommand&) = default;
	TACCommand& operator=(TACCommand&&) = default;

	qtac::String command() const { return _command; }

	static bool contains(const qtac::String& command, const TACCommands& tacCommands)
	{
		for (const auto& tc : tacCommands)
			if (tc._command == command)
				return true;
		return false;
	}

	static TACCommand find(const qtac::String& command, const TACCommands& tacCommands)
	{
		for (const auto& tc : tacCommands)
			if (tc._command == command)
				return tc;
		return TACCommand{};
	}

	static TACCommand find(PinID pin, const TACCommands& tacCommands)
	{
		for (const auto& tc : tacCommands)
			if (tc._pin == pin)
				return tc;
		return TACCommand{};
	}

	PinID           _pin{static_cast<PinID>(-1)};
	qtac::String    _command;
	qtac::String    _helpText;
	bool            _currentState{false};
	bool            _isInverted{false};
	qtac::ByteArray _tabName;
	qtac::ByteArray _groupName;
	qtac::ByteArray _cellLocation;
};

#endif // QTAC_TACCOMMAND_H
