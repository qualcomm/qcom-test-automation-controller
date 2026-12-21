// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_SERIALPORTSETTINGS_H
#define QTAC_SERIALPORTSETTINGS_H

#include <cstdint>

namespace qtac {

struct SerialPortSettings
{
	SerialPortSettings() = default;
	SerialPortSettings(const SerialPortSettings&) = default;
	SerialPortSettings& operator=(const SerialPortSettings&) = default;

	int32_t  baudRate{115200};
	int      dataBits{8};
	int      parity{0};       // 0=none, 1=odd, 2=even
	int      stopBits{1};
	int      flowControl{0};  // 0=none
};

} // namespace qtac

#endif // QTAC_SERIALPORTSETTINGS_H
