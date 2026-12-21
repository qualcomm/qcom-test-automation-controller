// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy

#ifndef QTAC_DEBUGBOARDTYPE_H
#define QTAC_DEBUGBOARDTYPE_H

#include <qtac/String.h>

enum DebugBoardType
{
	eUnknownDebugBoard,
	eSpiderBoard,
	ePSOC,
	eFTDI,
	ePIC32CXAuto,
	eFT232H,
	eSTM32
};

inline qtac::String debugBoardTypeToString(DebugBoardType type)
{
	switch (type)
	{
	case eSpiderBoard:  return "SpiderBoard";
	case ePSOC:         return "PSOC";
	case eFTDI:         return "FTDI";
	case ePIC32CXAuto:  return "PIC32CXAuto";
	case eFT232H:       return "FT232H";
	case eSTM32:        return "STM32";
	default:            return "Unknown";
	}
}

inline DebugBoardType debugBoardTypeFromString(const qtac::String& boardString)
{
	qtac::String lower = boardString.toLower();
	if (lower == "spiderboard") return eSpiderBoard;
	if (lower == "psoc")        return ePSOC;
	if (lower == "ftdi")        return eFTDI;
	if (lower == "pic32cxauto") return ePIC32CXAuto;
	if (lower == "ft232h")      return eFT232H;
	if (lower == "stm32")       return eSTM32;
	return eUnknownDebugBoard;
}

// ---------------------------------------------------------------------------
// PSoC variant enums (mirrors upstream qcommon-console DebugBoardType.h)
// ---------------------------------------------------------------------------

enum PSOCVariant
{
	ePSOCUnknown,
	ePSOCGPIO,
	ePSOCGPIOIIC
};

enum PSOCIICVariant
{
	ePSOCIICUnknown,
	eKTS1622EUAATR,
	eTCA9534APWR
};

inline qtac::String psocVariantToString(PSOCVariant v)
{
	switch (v)
	{
	case ePSOCGPIO:    return "GPIO";
	case ePSOCGPIOIIC: return "GPIOIIC";
	default:           return "Unknown";
	}
}

inline PSOCVariant psocVariantFromString(const qtac::String& s)
{
	if (s == "GPIO")    return ePSOCGPIO;
	if (s == "GPIOIIC") return ePSOCGPIOIIC;
	return ePSOCUnknown;
}

inline qtac::String psocSlaveToString(PSOCIICVariant v)
{
	switch (v)
	{
	case eKTS1622EUAATR: return "KTS1622EUAATR";
	case eTCA9534APWR:   return "TCA9534APWR";
	default:             return "Unknown";
	}
}

inline PSOCIICVariant psocSlaveFromString(const qtac::String& s)
{
	if (s == "KTS1622EUAATR") return eKTS1622EUAATR;
	if (s == "TCA9534APWR")   return eTCA9534APWR;
	return ePSOCIICUnknown;
}

#endif // QTAC_DEBUGBOARDTYPE_H
