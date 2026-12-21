// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_SIZE_H
#define QTAC_SIZE_H

namespace qtac {

// Replaces QSize — integer width/height pair.
struct Size
{
	int _width{0};
	int _height{0};

	Size() = default;
	Size(int width, int height) : _width(width), _height(height) {}

	int width() const { return _width; }
	int height() const { return _height; }

	void setWidth(int width) { _width = width; }
	void setHeight(int height) { _height = height; }

	bool isValid() const { return _width >= 0 && _height >= 0; }
	bool isEmpty() const { return _width <= 0 || _height <= 0; }
	bool isNull() const { return _width == 0 && _height == 0; }

	friend bool operator==(const Size& lhs, const Size& rhs)
	{
		return lhs._width == rhs._width && lhs._height == rhs._height;
	}
	friend bool operator!=(const Size& lhs, const Size& rhs)
	{
		return !(lhs == rhs);
	}
};

} // namespace qtac

#endif // QTAC_SIZE_H
