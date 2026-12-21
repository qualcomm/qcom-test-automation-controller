// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// POSIX (Linux/macOS) implementation of SerialPortInfo::availablePorts().
// libserialport reads VID/PID and serial number from sysfs on Linux,
// which works correctly without any additional registry fallback.

#include <qtac/SerialPortInfo.h>

#include <libserialport.h>

namespace qtac {

SerialPortInfos SerialPortInfo::availablePorts()
{
	SerialPortInfos result;

	sp_port** portList = nullptr;
	if (sp_list_ports(&portList) != SP_OK || portList == nullptr)
		return result;

	for (int i = 0; portList[i] != nullptr; ++i)
	{
		SerialPortInfo info;

		const char* name = sp_get_port_name(portList[i]);
		const char* desc = sp_get_port_description(portList[i]);
		if (name) info.setPortName(qtac::String(name));
		if (desc) info.setDescription(qtac::String(desc));

		if (sp_get_port_transport(portList[i]) == SP_TRANSPORT_USB)
		{
			const char* serial = sp_get_port_usb_serial(portList[i]);
			if (serial) info.setSerialNumber(qtac::String(serial));

			int vid = 0, pid = 0;
			sp_get_port_usb_vid_pid(portList[i], &vid, &pid);
			info.setVendorIdentifier(static_cast<uint16_t>(vid));
			info.setProductIdentifier(static_cast<uint16_t>(pid));
		}

		result.push_back(info);
	}

	sp_free_port_list(portList);
	return result;
}

} // namespace qtac
