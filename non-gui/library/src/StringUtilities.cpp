// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#include <qtac/StringUtilities.h>
#include <qtac/StringList.h>

#include <cctype>
#include <cstdint>

namespace qtac {

qtac::String toCamelCase(const qtac::String& camelCaseMe, char splitChar, bool skipEmpty)
{
	qtac::StringList parts = camelCaseMe.split(splitChar);
	qtac::String result;
	for (int i = 0; i < static_cast<int>(parts.size()); ++i)
	{
		qtac::String part = parts[i];
		if (skipEmpty && part.isEmpty())
			continue;
		if (!part.isEmpty())
		{
			std::string s = part.toStdString();
			s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
			result += qtac::String(s);
		}
	}
	return result;
}

bool isAlphaNumeric(const qtac::ByteArray& testMe)
{
	for (char c : testMe)
	{
		if (!std::isalnum(static_cast<unsigned char>(c)))
			return false;
	}
	return true;
}

qtac::String fromBool(bool value)
{
	return value ? qtac::String("true") : qtac::String("false");
}

qtac::String fromPoint(const qtac::Point& value)
{
	return qtac::String::number(value.x()) + qtac::String(",") + qtac::String::number(value.y());
}

qtac::Point toPoint(const qtac::String& value)
{
	qtac::StringList temp = value.split(',');
	if (static_cast<int>(temp.size()) >= 2)
		return qtac::Point(temp[0].toInt(), temp[1].toInt());
	return qtac::Point(-1, -1);
}

HashType strHash(const qtac::String& hashMe)
{
	return arrayHash(hashMe.toLatin1());
}

HashType arrayHash(const qtac::ByteArray& hashMe)
{
	uint64_t result{0};
	const uint64_t p = 257;
	const uint64_t m = 1000000009ULL;
	uint64_t p_pow = 1;
	for (char c : hashMe)
	{
		result = (result + static_cast<uint64_t>(c - 'a' + 1) * p_pow) % m;
		p_pow = (p_pow * p) % m;
	}
	return result;
}

} // namespace qtac
