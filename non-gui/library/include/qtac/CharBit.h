// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: msimpson

#ifndef QTAC_CHARBIT_H
#define QTAC_CHARBIT_H

namespace qtac {

class CharBit
{
public:
	CharBit() = default;

	void set(int position, bool value = true)
	{
		if (value)
			_bits |= static_cast<unsigned char>(1 << (position % 8));
		else
			_bits &= static_cast<unsigned char>(~(1 << (position % 8)));
	}

	unsigned char* value()
	{
		return &_bits;
	}

private:
	unsigned char _bits{0};
};

} // namespace qtac

#endif // QTAC_CHARBIT_H
