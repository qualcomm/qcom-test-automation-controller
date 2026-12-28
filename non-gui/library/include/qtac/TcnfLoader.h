// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_TCNFLOADER_H
#define QTAC_TCNFLOADER_H

#include <qtac/FTDIPlatformConfiguration.h>
#include <qtac/PSOCPlatformConfiguration.h>
#include <qtac/PIC32CXPlatformConfiguration.h>
#include <qtac/DebugBoardType.h>
#include <qtac/PlatformID.h>
#include <qtac/String.h>

#include <memory>
#include <string>

struct TcnfMetadata
{
    PlatformID platformID{MICRO_EPM_BOARD_ID_UNKNOWN};
    DebugBoardType boardType{eUnknownDebugBoard};
};

// -----------------------------------------------------------------------
// TcnfLoader
//
// Opens a .tcnf file (JSON) and populates the appropriate platform
// configuration object.  Returns false if the file cannot be opened or
// parsed, or if the platform_type does not match the requested type.
//
// Usage:
//   // PSOC device open():
//   auto* cfg = new _PSOCPlatformConfiguration;
//   TcnfLoader::loadPSOC(platformEntry->_path.toStdString(), cfg);
//
//   // FTDI device open():
//   auto* cfg = new _FTDIPlatformConfiguration(chipCount);
//   TcnfLoader::loadFTDI(platformEntry->_path.toStdString(), cfg);
//
//   // PIC32CX device open():
//   auto* cfg = new _PIC32CXPlatformConfiguration;
//   TcnfLoader::loadPIC32CX(platformEntry->_path.toStdString(), cfg);
// -----------------------------------------------------------------------

class TcnfLoader
{
public:
    TcnfLoader() = delete;

    static bool readMetadata(const std::string& path, TcnfMetadata& metadata,
                             std::string& errorMessage);
    static bool loadPSOC   (const std::string& path, _PSOCPlatformConfiguration*    cfg);
    static bool loadFTDI   (const std::string& path, _FTDIPlatformConfiguration*    cfg);
    static bool loadPIC32CX(const std::string& path, _PIC32CXPlatformConfiguration* cfg);
};

#endif // QTAC_TCNFLOADER_H
