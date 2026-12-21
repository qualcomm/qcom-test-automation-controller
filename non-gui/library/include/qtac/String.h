// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_STRING_H
#define QTAC_STRING_H

#include <qtac/ByteArray.h>
#include <string>
#include <vector>
#include <cstdint>

#ifdef _WIN32
#include <string> // for std::wstring
#endif

namespace qtac {

class StringList;

class String
{
public:
	String();
	String(const char* str);
	String(const char* str, int size);
	String(const std::string& str);
	String(std::string&& str);
	String(const ByteArray& ba);
	String(char ch);

#ifdef _WIN32
	static String fromStdWString(const std::wstring& wstr);
	std::wstring toStdWString() const;
#endif

	// --- Size ---
	int size() const;
	int length() const;
	bool isEmpty() const;
	bool isNull() const;
	void clear();

	// --- Data access ---
	const char* constData() const;
	const char* data() const;
	char* data();
	std::string toStdString() const;

	// --- Conversion to ByteArray ---
	ByteArray toLatin1() const;

	// --- Numeric conversions ---
	int toInt(bool* ok = nullptr, int base = 10) const;
	unsigned int toUInt(bool* ok = nullptr, int base = 10) const;
	long long toLongLong(bool* ok = nullptr, int base = 10) const;
	unsigned long long toULongLong(bool* ok = nullptr, int base = 10) const;
	double toDouble(bool* ok = nullptr) const;

	// --- Case conversion ---
	String toUpper() const;
	String toLower() const;

	// --- Trimming ---
	String trimmed() const;
	String simplified() const;

	// --- Search ---
	bool contains(const String& str, bool caseSensitive = true) const;
	bool contains(char ch, bool caseSensitive = true) const;
	int indexOf(const String& str, int from = 0) const;
	int indexOf(char ch, int from = 0) const;
	bool startsWith(const String& str, bool caseSensitive = true) const;
	bool startsWith(char ch, bool caseSensitive = true) const;
	bool endsWith(const String& str, bool caseSensitive = true) const;
	bool endsWith(char ch, bool caseSensitive = true) const;

	// --- Substrings ---
	String left(int len) const;
	String right(int len) const;
	String mid(int position, int len = -1) const;

	// --- Split ---
	StringList split(const String& separator) const;
	StringList split(char separator) const;

	// --- Replace ---
	String& replace(const String& before, const String& after);
	String& replace(char before, char after);

	// --- Arg (Qt-style %1..%9 placeholder substitution) ---
	String arg(const String& a) const;
	String arg(int a) const;
	String arg(unsigned int a) const;
	String arg(long long a) const;
	String arg(unsigned long long a) const;
	String arg(double a, int fieldWidth = 0, char format = 'g', int precision = -1) const;
	String arg(const String& a1, const String& a2) const;
	String arg(const String& a1, const String& a2, const String& a3) const;

	// --- Compare ---
	int compare(const String& other, bool caseSensitive = true) const;
	static int compare(const String& s1, const String& s2, bool caseSensitive = true);

	// --- Static constructors ---
	static String number(int value, int base = 10);
	static String number(unsigned int value, int base = 10);
	static String number(long long value, int base = 10);
	static String number(unsigned long long value, int base = 10);
	static String number(double value, char format = 'g', int precision = 6);

	// --- Append ---
	String& append(const String& str);
	String& append(char ch);

	// --- Operators ---
	String& operator+=(const String& other);
	String& operator+=(const char* str);
	String& operator+=(char ch);

	friend String operator+(const String& lhs, const String& rhs);
	friend String operator+(const String& lhs, const char* rhs);
	friend String operator+(const char* lhs, const String& rhs);

	// --- Comparison operators ---
	friend bool operator==(const String& lhs, const String& rhs);
	friend bool operator!=(const String& lhs, const String& rhs);
	friend bool operator<(const String& lhs, const String& rhs);
	friend bool operator>(const String& lhs, const String& rhs);
	friend bool operator<=(const String& lhs, const String& rhs);
	friend bool operator>=(const String& lhs, const String& rhs);
	friend bool operator==(const String& lhs, const char* rhs);
	friend bool operator==(const char* lhs, const String& rhs);
	friend bool operator!=(const String& lhs, const char* rhs);
	friend bool operator!=(const char* lhs, const String& rhs);

	// --- Iterators ---
	using iterator = std::string::iterator;
	using const_iterator = std::string::const_iterator;

	iterator begin();
	iterator end();
	const_iterator begin() const;
	const_iterator end() const;
	const_iterator cbegin() const;
	const_iterator cend() const;

	// --- Hashing support ---
	struct Hash {
		size_t operator()(const String& s) const;
	};

private:
	std::string _data;
	bool _isNull = true;

	String argHelper(const String& a, int placeholder) const;
};

// QStringLiteral equivalent — just constructs a String
#ifndef QStringLiteral
#define QStringLiteral(str) qtac::String(str)
#endif

} // namespace qtac

#endif // QTAC_STRING_H
