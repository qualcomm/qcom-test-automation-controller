// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_PLATFORMID_H
#define QTAC_PLATFORMID_H

#include <qtac/String.h>
#include <qtac/ByteArray.h>
#include <qtac/List.h>
#include <qtac/Map.h>
#include <qtac/DebugBoardType.h>
#include <qtac/FTDIPinSet.h>

#include <cstdint>
#include <memory>
#include <string>

using PlatformID = uint32_t;

const PlatformID MICRO_EPM_BOARD_ID_UNKNOWN{0};
const PlatformID ALPACA_LITE_ID{13};
const PlatformID ALPACA_PIC32CX_ID{50};
const PlatformID ALPACA_BUGHOPPER_ID{80};
const PlatformID ALPACA_STM32_ID{95};

const qtac::ByteArray kBugHopperUSBDescriptor{"ALPACA-BugHopper"};

struct _PlatformEntry
{
	_PlatformEntry()
	{
		for (int i = 0; i < kMaxPinSetCount; ++i)
			_pinSets[i] = NoOptions;
	}

	_PlatformEntry(PlatformID platformID, DebugBoardType boardType,
	               const qtac::String& description,
	               const qtac::String& path = qtac::String(),
	               const qtac::ByteArray& usbDescriptor = qtac::ByteArray())
		: _platformID(platformID)
		, _boardtype(boardType)
		, _description(description)
		, _path(path)
		, _usbDescriptor(usbDescriptor)
	{
		for (int i = 0; i < kMaxPinSetCount; ++i)
			_pinSets[i] = NoOptions;
	}

	PlatformID      _platformID{0};
	DebugBoardType  _boardtype{eUnknownDebugBoard};
	qtac::String    _description;
	qtac::ByteArray _usbDescriptor;
	qtac::String    _path;
	FTDIPinSets     _pinSets[kMaxPinSetCount];
	uint32_t        _revision{0};
	uint32_t        _firmwareChip{0};
};

using PlatformEntry    = std::shared_ptr<_PlatformEntry>;
using PlatformIDList   = qtac::List<PlatformEntry>;
using PlatformIDs      = qtac::Map<PlatformID, PlatformEntry>;

class PlatformContainer
{
public:
	PlatformContainer() = delete;
	PlatformContainer(const PlatformContainer&) = delete;
	~PlatformContainer() = delete;

	static void initialize();
	static PlatformIDList getEntries();
	static void addEntry(PlatformEntry platformEntry);
	static bool setConfigurationFileOverride(const std::string& filePath, std::string& errorMessage);
	static void clearConfigurationFileOverride();
	static std::string configurationFileOverridePath();
	static qtac::String configurationPath(PlatformID platformID);

	static qtac::String toString(PlatformID platformID);
	static PlatformID fromUSBDescriptor(const qtac::ByteArray& usbDescriptor);
	static PlatformID fromRevision(uint32_t revision, DebugBoardType boardType);
	static PlatformID fromFirmwareChip(uint32_t firmwareChip, DebugBoardType boardType);
	static DebugBoardType getDebugBoardType(PlatformID platformID);
	static PlatformIDList getDebugBoards();
	static PlatformIDList getDebugBoardsOfType(DebugBoardType debugBoardType);

private:
	static void initializeDynamic();
	static PlatformIDs _platformIds;
	static PlatformID _configurationFileOverridePlatformId;
	static std::string _configurationFileOverridePath;
};

#endif // QTAC_PLATFORMID_H
