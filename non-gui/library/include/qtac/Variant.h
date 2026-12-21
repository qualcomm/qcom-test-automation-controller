// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_VARIANT_H
#define QTAC_VARIANT_H

#include <qtac/String.h>
#include <qtac/ByteArray.h>
#include <cstdint>
#include <new>

namespace qtac {

class Variant
{
public:
	enum class Type {
		Invalid,
		Bool,
		Int,
		UInt,
		LongLong,
		ULongLong,
		Double,
		String,
		ByteArray
	};

	Variant();
	Variant(bool value);
	Variant(int value);
	Variant(unsigned int value);
	Variant(long long value);
	Variant(unsigned long long value);
	Variant(double value);
	Variant(const qtac::String& value);
	Variant(const char* value);
	Variant(const ByteArray& value);
	Variant(const Variant& other);
	Variant& operator=(const Variant& other);
	~Variant();

	// --- Type checking ---
	bool isValid() const;
	Type type() const;

	// --- Value access ---
	bool toBool() const;
	int toInt(bool* ok = nullptr) const;
	unsigned int toUInt(bool* ok = nullptr) const;
	long long toLongLong(bool* ok = nullptr) const;
	unsigned long long toULongLong(bool* ok = nullptr) const;
	double toDouble(bool* ok = nullptr) const;
	qtac::String toString() const;
	ByteArray toByteArray() const;

	// --- Template value access ---
	template<typename T>
	T value() const;

	// --- Comparison ---
	friend bool operator==(const Variant& lhs, const Variant& rhs);
	friend bool operator!=(const Variant& lhs, const Variant& rhs);

	// Storage is public so that placement-new helpers in Variant.cpp can access it.
	// _data itself remains private.
public:
	union Storage {
		bool               b;
		int                i;
		unsigned int       u;
		long long          ll;
		unsigned long long ull;
		double             d;
		// Non-trivial types stored via placement new
		char               str[sizeof(qtac::String)];
		char               ba[sizeof(qtac::ByteArray)];

		Storage() {}
		~Storage() {}
	};

private:
	void _destroy();
	void _copyFrom(const Variant& other);

	Type    _type;
	Storage _data;
};

// --- Template specializations ---

template<> inline bool Variant::value<bool>() const { return toBool(); }
template<> inline int Variant::value<int>() const { return toInt(); }
template<> inline unsigned int Variant::value<unsigned int>() const { return toUInt(); }
template<> inline long long Variant::value<long long>() const { return toLongLong(); }
template<> inline unsigned long long Variant::value<unsigned long long>() const { return toULongLong(); }
template<> inline String Variant::value<String>() const { return toString(); }
template<> inline ByteArray Variant::value<ByteArray>() const { return toByteArray(); }

} // namespace qtac

#endif // QTAC_VARIANT_H
