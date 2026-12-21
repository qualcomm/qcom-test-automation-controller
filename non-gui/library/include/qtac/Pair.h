// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_PAIR_H
#define QTAC_PAIR_H

#include <utility>

namespace qtac {

template<typename T1, typename T2>
using Pair = std::pair<T1, T2>;

template<typename T1, typename T2>
Pair<T1, T2> makePair(const T1& first, const T2& second)
{
	return std::make_pair(first, second);
}

} // namespace qtac

#endif // QTAC_PAIR_H
