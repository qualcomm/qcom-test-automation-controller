// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy
// Qt-free reimplementation of TACCommandHashes.h from qcommon-console.

#pragma once

#include <qtac/StringUtilities.h>

// Command hash constants — generated at compile time by computeHashStr().
// The strings here are the canonical command names passed to encode().
constexpr HashType kVersionCommandHash              {computeHashStr("Version")};
constexpr HashType kGetNameCommandHash              {computeHashStr("Get Name")};
constexpr HashType kSetNameCommandHash              {computeHashStr("Set Name")};
constexpr HashType kGetUUIDCommandHash              {computeHashStr("Get UUID")};
constexpr HashType kGetPlatformIDCommandHash        {computeHashStr("Get Platform ID")};
constexpr HashType kGetResetCountCommandHash        {computeHashStr("Get Reset Count")};
constexpr HashType kClearResetCountCommandHash      {computeHashStr("Clear Reset Count")};
constexpr HashType kI2CReadRegisterCommandHash      {computeHashStr("I2C Read Register")};
constexpr HashType kI2CReadRegisterValueCommandHash {computeHashStr("I2C Read Register Value")};
constexpr HashType kI2CWriteRegisterCommandHash     {computeHashStr("I2C Write Register")};
constexpr HashType kSetPinCommandHash               {computeHashStr("SetPin")};

// PIC32CX hashes
constexpr HashType kPIC32CXClearBufferHash          {computeHashStr("echo 1")};
constexpr HashType kPIC32CXVersionCommandHash       {computeHashStr("*IDN?")};
constexpr HashType kPIC32CXSetPinCommandHash        {computeHashStr("CONF:DIG:ON")};
