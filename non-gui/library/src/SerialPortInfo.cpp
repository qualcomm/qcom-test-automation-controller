// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Platform-independent helpers for SerialPortInfo.
// availablePorts() is implemented in SerialPortInfo_win32.cpp / SerialPortInfo_posix.cpp.

#include <qtac/SerialPortInfo.h>

namespace qtac {

bool equal(const SerialPortInfos& si1, const SerialPortInfos& si2)
{
	if (si1.size() != si2.size()) return false;
	for (size_t i = 0; i < si1.size(); ++i)
		if (!(si1[i] == si2[i])) return false;
	return true;
}

} // namespace qtac
