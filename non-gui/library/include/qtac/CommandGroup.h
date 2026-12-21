// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#ifndef QTAC_COMMANDGROUP_H
#define QTAC_COMMANDGROUP_H

#include <qtac/String.h>
#include <qtac/StringList.h>

enum CommandGroups
{
	eUnknownCommandGroup = 0,
	eConnectionGroup,
	eButtonGroup,
	eSwitchGroup,
	eQuickSettingsGroup
};

class CommandGroup
{
public:
	static qtac::String toString(CommandGroups commandGroup)
	{
		switch (commandGroup)
		{
		case eConnectionGroup:   return "Connections";
		case eButtonGroup:       return "Buttons";
		case eSwitchGroup:       return "Switches";
		case eQuickSettingsGroup: return "Quick Settings";
		default: break;
		}
		return qtac::String();
	}

	static qtac::StringList toStringList()
	{
		qtac::StringList result;
		result.append("<Select Pin Group>");
		result.append(toString(eConnectionGroup));
		result.append(toString(eButtonGroup));
		result.append(toString(eSwitchGroup));
		result.append(toString(eQuickSettingsGroup));
		return result;
	}

	static CommandGroups fromString(const qtac::String& commandGroupStr)
	{
		qtac::String temp = commandGroupStr.toLower();
		if (temp == "connections")    return eConnectionGroup;
		if (temp == "buttons")        return eButtonGroup;
		if (temp == "switches")       return eSwitchGroup;
		if (temp == "quick settings") return eQuickSettingsGroup;
		return eUnknownCommandGroup;
	}
};

#endif // QTAC_COMMANDGROUP_H
