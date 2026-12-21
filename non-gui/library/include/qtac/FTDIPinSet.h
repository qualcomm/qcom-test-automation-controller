// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Authors: Michael Simpson, Biswajit Roy

#ifndef QTAC_FTDIPINSET_H
#define QTAC_FTDIPINSET_H

#include <cstdint>

namespace qtac {

const int kMaxPinSetCount{4};

enum FTDIPinSet : uint32_t
{
	NoOptions = 0x0,
	eA        = 0x1,
	eB        = 0x2,
	eC        = 0x4,
	eD        = 0x8
};

// Replaces Q_DECLARE_FLAGS(FTDIPinSets, FTDIPinSet)
using FTDIPinSets = uint32_t;

constexpr FTDIPinSets operator|(FTDIPinSet a, FTDIPinSet b)
{
	return static_cast<uint32_t>(a) | static_cast<uint32_t>(b);
}

constexpr FTDIPinSets operator|(FTDIPinSets a, FTDIPinSet b)
{
	return a | static_cast<uint32_t>(b);
}

inline bool testFlag(FTDIPinSets set, FTDIPinSet flag)
{
	return (set & static_cast<uint32_t>(flag)) != 0;
}

} // namespace qtac

// Bring into global namespace so code using unqualified FTDIPinSet/FTDIPinSets still compiles
using qtac::FTDIPinSet;
using qtac::FTDIPinSets;
using qtac::NoOptions;
using qtac::eA;
using qtac::eB;
using qtac::eC;
using qtac::eD;
using qtac::testFlag;
using qtac::kMaxPinSetCount;

#endif // QTAC_FTDIPINSET_H
