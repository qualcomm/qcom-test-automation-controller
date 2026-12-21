// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Adapted from tac-core/SerialPort.h — uses qtac:: types, removes QCommonConsoleGlobal.h

#ifndef QTAC_SERIALPORT_H
#define QTAC_SERIALPORT_H

#include <qtac/ByteArray.h>
#include <qtac/String.h>
#include <qtac/SerialPortSettings.h>

#include <cstdint>
#include <functional>

// libserialport forward declaration — avoids pulling the full header into every TU
struct sp_port;

namespace qtac {

class SerialPortInfo;

class SerialPort
{
public:
	explicit SerialPort(const qtac::String& portName);
	explicit SerialPort(const SerialPortInfo& portInfo);
	~SerialPort();

	SerialPort(const SerialPort&) = delete;
	SerialPort& operator=(const SerialPort&) = delete;

	SerialPortSettings settings() const { return _settings; }
	void setSettings(const SerialPortSettings& s) { _settings = s; }

	bool open();
	void close();
	bool isOpen() const { return _port != nullptr; }

	// Blocking read — waits up to timeout_ms for at least 1 byte, then drains
	qtac::ByteArray readAll(uint32_t timeout_ms = 10);

	// Blocking write — waits up to timeout_ms for the write to complete
	int write(const qtac::ByteArray& data, uint32_t timeout_ms = 1000);

	// Returns true if data arrives within timeout_ms (does not consume bytes)
	bool waitForReadyRead(uint32_t timeout_ms = 10);

	// Flush input and output buffers
	bool clear();

	qtac::String portName() const { return _portName; }
	qtac::String errorString() const { return _lastError; }

	// Callbacks (replace Qt signals; set before calling open())
	std::function<void()>    onPortOpened;
	std::function<void()>    onPortClosed;
	std::function<void()>    onReadyRead;
	std::function<void(int)> onErrorOccurred;

private:
	sp_port*           _port{nullptr};
	qtac::String       _portName;
	SerialPortSettings _settings;
	qtac::String       _lastError;

	void applySettings();
};

} // namespace qtac

#endif // QTAC_SERIALPORT_H
