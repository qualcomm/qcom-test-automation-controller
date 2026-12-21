// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Adapted from tac-core/SerialPort.cpp — uses qtac:: types

#include <qtac/SerialPort.h>
#include <qtac/SerialPortInfo.h>

#include <chrono>
#include <thread>

// Include libserialport only in the .cpp to avoid polluting headers
#include <libserialport.h>

namespace qtac {

SerialPort::SerialPort(const qtac::String& portName)
	: _portName(portName)
{
}

SerialPort::SerialPort(const SerialPortInfo& portInfo)
	: _portName(portInfo.portName())
{
}

SerialPort::~SerialPort()
{
	close();
}

bool SerialPort::open()
{
	if (_port != nullptr)
		close();

	sp_port* port = nullptr;
	if (sp_get_port_by_name(_portName.constData(), &port) != SP_OK)
	{
		_lastError = "Port not found: " + _portName;
		return false;
	}

	if (sp_open(port, SP_MODE_READ_WRITE) != SP_OK)
	{
		_lastError = sp_last_error_message();
		sp_free_port(port);
		return false;
	}

	_port = port;
	applySettings();

	if (onPortOpened) onPortOpened();
	return true;
}

void SerialPort::close()
{
	if (_port != nullptr)
	{
		sp_close(_port);
		sp_free_port(_port);
		_port = nullptr;
		if (onPortClosed) onPortClosed();
	}
}

void SerialPort::applySettings()
{
	if (_port == nullptr) return;

	sp_set_baudrate(_port, _settings.baudRate);
	sp_set_bits(_port, _settings.dataBits);
	sp_set_parity(_port, static_cast<sp_parity>(_settings.parity));
	sp_set_stopbits(_port, _settings.stopBits);
	sp_set_flowcontrol(_port, static_cast<sp_flowcontrol>(_settings.flowControl));

	// Assert DTR and RTS — QSerialPort does this by default on open().
	// Many USB-serial devices (PSoC, PIC32CX) require DTR high to enable communication.
	sp_set_dtr(_port, SP_DTR_ON);
	sp_set_rts(_port, SP_RTS_ON);
}

qtac::ByteArray SerialPort::readAll(uint32_t timeout_ms)
{
	if (_port == nullptr) return {};

	char buf[4096];
	sp_return n = sp_blocking_read_next(_port, buf, sizeof(buf), timeout_ms);
	if (n <= 0) return {};

	qtac::ByteArray result(buf, static_cast<int>(n));

	// Drain any remaining bytes non-blocking
	sp_return extra;
	while ((extra = sp_nonblocking_read(_port, buf, sizeof(buf))) > 0)
		result.append(buf, static_cast<int>(extra));

	return result;
}

int SerialPort::write(const qtac::ByteArray& data, uint32_t timeout_ms)
{
	if (_port == nullptr) return -1;
	sp_return n = sp_blocking_write(_port, data.constData(),
	                                static_cast<size_t>(data.size()), timeout_ms);
	return static_cast<int>(n);
}

bool SerialPort::waitForReadyRead(uint32_t timeout_ms)
{
	if (_port == nullptr) return false;

	uint32_t elapsed = 0;
	const uint32_t pollInterval = 1; // ms

	while (elapsed < timeout_ms)
	{
		sp_return waiting = sp_input_waiting(_port);
		if (waiting > 0)
		{
			if (onReadyRead) onReadyRead();
			return true;
		}
		if (waiting < 0) return false; // error

		std::this_thread::sleep_for(std::chrono::milliseconds(pollInterval));
		elapsed += pollInterval;
	}

	sp_return waiting = sp_input_waiting(_port);
	if (waiting > 0)
	{
		if (onReadyRead) onReadyRead();
		return true;
	}
	return false;
}

bool SerialPort::clear()
{
	if (_port == nullptr) return false;
	return sp_flush(_port, SP_BUF_BOTH) == SP_OK;
}

} // namespace qtac
