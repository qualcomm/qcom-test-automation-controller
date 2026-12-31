// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_FTDICHIPSET_H
#define QTAC_FTDICHIPSET_H

#include <qtac/CharBit.h>
#include <qtac/FTDIPinSet.h>
#include <qtac/PlatformID.h>
#include <qtac/StringUtilities.h>
#include <qtac/ByteArray.h>
#include <qtac/List.h>
#include <qtac/Map.h>

#include <cstdint>
#include <memory>

namespace qtac {

class _FTDIChipset;

using FTDIChipset    = std::shared_ptr<_FTDIChipset>;
using FTDIChipsetList = qtac::List<FTDIChipset>;
using FTDIChipsetMap  = qtac::Map<HashType, FTDIChipset>;

class _FTDIChipset
{
public:
	_FTDIChipset(const _FTDIChipset&) = delete;
	_FTDIChipset();
	~_FTDIChipset();

	static qtac::String ftidStatusToString(unsigned long status);

	static uint32_t getDeviceCount();
	static FTDIChipset getDevice(uint32_t deviceIndex);
	static FTDIChipset getDevice(const qtac::ByteArray& portName);
	static qtac::ByteArray normalizeSerialNumber(const qtac::ByteArray& segmentSerialNumber);

	bool open(FTDIPinSets pinsets);
	bool isOpen();
	void close();

	PlatformID platformID();
	void setPlatformID(PlatformID platformID);

	qtac::String versionString();
	qtac::String firmwareString();

	void reset()
	{
		_active = false;
	}

	bool active() const { return _active; }

	HashType hash();
	qtac::ByteArray serialNumber();
	bool newDevice();

	qtac::ByteArray portName() const { return _portName; }
	qtac::ByteArray usbDescriptor() const { return _usbDescriptor; }
	qtac::ByteArray lastError() const { return _lastError; }

	qtac::ByteArray aSerialNumber();
	void setASerialNumber(const qtac::ByteArray& sn);

	qtac::ByteArray bSerialNumber();
	void setBSerialNumber(const qtac::ByteArray& sn);

	qtac::ByteArray cSerialNumber();
	void setCSerialNumber(const qtac::ByteArray& sn);

	qtac::ByteArray dSerialNumber();
	void setDSerialNumber(const qtac::ByteArray& sn);

	bool write(uint8_t pin, bool state);

	DebugBoardType boardType() const { return _boardType; }
	void setBoardType(DebugBoardType boardType) { _boardType = boardType; }
	void setInvertMask(uint8_t mask) { _invertMask = mask; }

	// made public to allow traversal code to set these directly
	bool            _active{false};
	qtac::ByteArray _usbDescriptor;
	qtac::ByteArray _lastError;

private:
	static HashType hash(const qtac::ByteArray& serialNumber);
	void setSerialNumber(const qtac::ByteArray& serialNumber);
	static unsigned long long setCustomVIDPID();
	static bool hasDevice(HashType portHash);
	void setupHash(const qtac::ByteArray& segmentSerialNumber);
	void setupPortName();
	static PlatformID nameToPlatform(const qtac::ByteArray& deviceName);
	static void linuxTraversal();
	static void macOSTraversal();
	static void windowsTraversal();

	HashType        _hash{0};
	PlatformID      _platformID{ALPACA_LITE_ID};
	bool            _new{true};
	DebugBoardType  _boardType{eFTDI};
	uint8_t         _invertMask{0};
	CharBit         _aPins;
	CharBit         _bPins;
	CharBit         _cPins;
	CharBit         _dPins;

	qtac::ByteArray _serialNumber;
	qtac::ByteArray _portName;

	qtac::ByteArray _aSerialNumber;
	void*           _aHandle{nullptr};

	qtac::ByteArray _bSerialNumber;
	void*           _bHandle{nullptr};

	qtac::ByteArray _cSerialNumber;
	void*           _cHandle{nullptr};

	qtac::ByteArray _dSerialNumber;
	void*           _dHandle{nullptr};

	static FTDIChipsetList _ftdiChipsetList;
};

} // namespace qtac

// Bring into global namespace for convenience
using qtac::_FTDIChipset;
using qtac::FTDIChipset;
using qtac::FTDIChipsetList;
using qtac::FTDIChipsetMap;

#endif // QTAC_FTDICHIPSET_H
