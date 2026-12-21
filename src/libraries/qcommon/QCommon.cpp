// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "QCommon.h"

#include "QCommonConsole.h"

// QCommon
#include "ApplicationEnhancements.h"
#include "ConsoleApplicationEnhancements.h"

// QT
#include <QtGlobal>

void InitializeQCommon()
{
	Q_INIT_RESOURCE(QCResource);
	InitializeQCommonConsole();
}
