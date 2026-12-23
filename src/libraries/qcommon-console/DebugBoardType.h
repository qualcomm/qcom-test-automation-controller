// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DEBUGBOARDTYPE_H
#define DEBUGBOARDTYPE_H

#include "QCommonConsoleGlobal.h"

#include <QString>

enum DebugBoardType
{
	eUnknownDebugBoard,
	eSpiderBoard,
	ePSOC,
	eFTDI,
	ePIC32CXAuto,
	eFT232H,
	eSTM32,
	eFT2232H,	// FTDI FT2232H dual-channel board (A = VCP, B = D2XX). Appended so stored values (devicelist.json) keep their meaning.
};

enum PSOCVariant
{
	ePSOCUnknown,
	ePSOCGPIO,
	ePSOCGPIOIIC,
};

enum PSOCIICVariant
{
	ePSOCIICUnknown,
	eKTS1622EUAATR,
	eTCA9534APWR,
};

QString QCOMMONCONSOLE_EXPORT debugBoardTypeToString(DebugBoardType);
DebugBoardType QCOMMONCONSOLE_EXPORT debugBoardTypeFromString(const QString& boardString);

QString QCOMMONCONSOLE_EXPORT psocVariantToString(PSOCVariant psocVariant);
PSOCVariant QCOMMONCONSOLE_EXPORT psocVariantFromString(const QString& psocVariantString);

QString QCOMMONCONSOLE_EXPORT psocSlaveToString(const PSOCIICVariant slave);

#endif // DEBUGBOARDTYPE_H
