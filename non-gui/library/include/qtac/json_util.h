// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Compatibility shim for code that used to include this header directly.
// All types and helpers are now in <qtac/Json.h>; this header just re-exports
// them under the legacy qtac::json_util namespace.
//
// New code should include <qtac/Json.h> and use qtac::json::* directly.

#pragma once

#include <qtac/Json.h>
#include <string>

// Legacy type alias — previously this was boost::json::value.
using json_t = qtac::JsonValue;

namespace qtac {
namespace json_util {

// Object key accessors (match old signatures exactly)
inline std::string valueString(const JsonObject& obj,
                               const std::string& key,
                               const std::string& def = "")
{ return json::getString(obj, key, def); }

inline int valueInt(const JsonObject& obj, const std::string& key, int def = 0)
{ return json::getInt(obj, key, def); }

inline bool valueBool(const JsonObject& obj, const std::string& key, bool def = false)
{ return json::getBool(obj, key, def); }

// Value-level extractors
inline std::string toString(const JsonValue& v) { return json::toString(v); }
inline int         toInt   (const JsonValue& v) { return json::toInt(v);    }
inline bool        toBool  (const JsonValue& v) { return json::toBool(v);   }
inline unsigned    toUInt  (const JsonValue& v) { return json::toUInt(v);   }

} // namespace json_util
} // namespace qtac
