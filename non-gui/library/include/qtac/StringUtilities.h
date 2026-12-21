// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#ifndef QTAC_STRINGUTILITIES_H
#define QTAC_STRINGUTILITIES_H

#include <qtac/String.h>
#include <qtac/ByteArray.h>
#include <qtac/Point.h>

#include <cstdint>

using HashType = uint64_t;

namespace qtac {

qtac::String toCamelCase(const qtac::String& camelCaseMe, char splitChar = '_', bool skipEmpty = true);
bool isAlphaNumeric(const qtac::ByteArray& testMe);
qtac::String fromBool(bool value);

qtac::String fromPoint(const qtac::Point& value);
qtac::Point  toPoint(const qtac::String& value);

HashType strHash(const qtac::String& hashMe);
HashType arrayHash(const qtac::ByteArray& hashMe);

// Compile-time version of arrayHash for use in constexpr constants.
// Implements the identical polynomial hash: p=257, m=1e9+9, offset c-'a'+1.
// Wrapping of upper-case chars is reproduced via unsigned 64-bit arithmetic
// (c as unsigned + (2^64 - 96)) which equals static_cast<uint64_t>(c-'a'+1)
// for any char value, including negative ones on signed-char platforms.

// Constants for the hash computation
constexpr uint64_t kHashP = 257;
constexpr uint64_t kHashM = 1000000009ULL;
constexpr uint64_t kHashOffset = static_cast<uint64_t>(-static_cast<int>('a') + 1);

// Helper function for C++11 constexpr compatibility (recursive implementation)
constexpr HashType computeHashStrImpl(const char* str, std::size_t len, std::size_t i,
                                      uint64_t result, uint64_t p_pow) noexcept
{
    return (i >= len) ? result :
        computeHashStrImpl(str, len, i + 1,
            (result + ((static_cast<uint64_t>(static_cast<unsigned char>(str[i])) + kHashOffset) * p_pow)) % kHashM,
            (p_pow * kHashP) % kHashM);
}

constexpr HashType computeHashStr(const char* str, std::size_t len) noexcept
{
    return computeHashStrImpl(str, len, 0, 0, 1);
}

// Helper to compute string length at compile time
constexpr std::size_t constexprStrLen(const char* str, std::size_t i = 0) noexcept
{
    return str[i] ? constexprStrLen(str, i + 1) : i;
}

constexpr HashType computeHashStr(const char* str) noexcept
{
    return computeHashStr(str, constexprStrLen(str));
}

} // namespace qtac

// Bring into global namespace for unqualified use in migrated code
using qtac::strHash;
using qtac::arrayHash;
using qtac::fromBool;
using qtac::fromPoint;
using qtac::toPoint;
using qtac::toCamelCase;
using qtac::isAlphaNumeric;
using qtac::computeHashStr;

#endif // QTAC_STRINGUTILITIES_H
