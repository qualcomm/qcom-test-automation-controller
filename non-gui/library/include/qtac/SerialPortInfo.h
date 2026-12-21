// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Adapted from tac-core/SerialPortInfo.h — uses qtac:: types

#ifndef QTAC_SERIALPORTINFO_H
#define QTAC_SERIALPORTINFO_H

#include <qtac/String.h>

#include <cstdint>
#include <vector>

namespace qtac {

class SerialPortInfo;
using SerialPortInfos = std::vector<SerialPortInfo>;

class SerialPortInfo
{
public:
	SerialPortInfo() = default;
	explicit SerialPortInfo(const qtac::String& portName) : _portName(portName) {}
	SerialPortInfo(const SerialPortInfo&) = default;
	SerialPortInfo& operator=(const SerialPortInfo&) = default;

	bool isNull() const { return _portName.isEmpty(); }

	qtac::String portName()     const { return _portName; }
	qtac::String serialNumber() const { return _serialNumber; }
	qtac::String description()  const { return _description; }
	uint16_t vendorIdentifier()  const { return _vendorId; }
	uint16_t productIdentifier() const { return _productId; }
	uint16_t revision()          const { return _revision; }

	void setPortName(const qtac::String& s)     { _portName = s; }
	void setSerialNumber(const qtac::String& s) { _serialNumber = s; }
	void setDescription(const qtac::String& s)  { _description = s; }
	void setVendorIdentifier(uint16_t vid)      { _vendorId = vid; }
	void setProductIdentifier(uint16_t pid)     { _productId = pid; }
	void setRevision(uint16_t rev)              { _revision = rev; }

	bool matchesVidPid(uint16_t vid, uint16_t pid) const
	{
		return _vendorId == vid && _productId == pid;
	}

	// Enumerate available serial ports via libserialport.
	// Platform-specific implementation in SerialPortInfo_win32.cpp / SerialPortInfo_posix.cpp
	static SerialPortInfos availablePorts();

	bool operator==(const SerialPortInfo& o) const { return _portName == o._portName; }
	bool operator< (const SerialPortInfo& o) const { return _portName <  o._portName; }
	bool operator<=(const SerialPortInfo& o) const { return _portName <= o._portName; }

private:
	qtac::String _portName;
	qtac::String _serialNumber;
	qtac::String _description;
	uint16_t     _vendorId{0};
	uint16_t     _productId{0};
	uint16_t     _revision{0};
};

bool equal(const SerialPortInfos& si1, const SerialPortInfos& si2);

} // namespace qtac

#endif // QTAC_SERIALPORTINFO_H
