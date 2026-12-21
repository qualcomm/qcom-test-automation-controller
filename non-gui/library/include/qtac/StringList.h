// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QTAC_STRINGLIST_H
#define QTAC_STRINGLIST_H

#include <qtac/String.h>
#include <vector>
#include <initializer_list>

namespace qtac {

class StringList
{
public:
	StringList();
	StringList(std::initializer_list<String> init);
	StringList(const std::vector<String>& vec);
	StringList(std::vector<String>&& vec);

	// --- Size ---
	int size() const;
	int count() const;
	bool isEmpty() const;

	// --- Element access ---
	const String& at(int index) const;
	String& operator[](int index);
	const String& operator[](int index) const;
	const String& first() const;
	const String& last() const;

	// --- Modification ---
	void append(const String& str);
	void append(const StringList& other);
	void prepend(const String& str);
	void insert(int index, const String& str);
	void removeAt(int index);
	void clear();

	// --- Search ---
	bool contains(const String& str) const;
	int indexOf(const String& str) const;

	// --- Operations ---
	String join(const String& separator) const;
	String join(char separator) const;
	StringList filter(const String& str) const;

	// --- Operators ---
	StringList& operator<<(const String& str);
	StringList& operator+=(const String& str);
	StringList& operator+=(const StringList& other);

	// --- Iterators ---
	using iterator = std::vector<String>::iterator;
	using const_iterator = std::vector<String>::const_iterator;

	iterator begin();
	iterator end();
	const_iterator begin() const;
	const_iterator end() const;
	const_iterator cbegin() const;
	const_iterator cend() const;

	// --- Conversion ---
	std::vector<String>& toVector();
	const std::vector<String>& toVector() const;

private:
	std::vector<String> _data;
};

} // namespace qtac

#endif // QTAC_STRINGLIST_H
