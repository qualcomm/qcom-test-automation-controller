// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_POINT_H
#define QTAC_POINT_H

namespace qtac {

// Replaces QPoint — integer 2D coordinate pair.
struct Point
{
	int _x{0};
	int _y{0};

	Point() = default;
	Point(int x, int y) : _x(x), _y(y) {}

	int x() const { return _x; }
	int y() const { return _y; }

	void setX(int x) { _x = x; }
	void setY(int y) { _y = y; }

	bool isNull() const { return _x == 0 && _y == 0; }

	friend bool operator==(const Point& lhs, const Point& rhs)
	{
		return lhs._x == rhs._x && lhs._y == rhs._y;
	}
	friend bool operator!=(const Point& lhs, const Point& rhs)
	{
		return !(lhs == rhs);
	}
};

} // namespace qtac

#endif // QTAC_POINT_H
