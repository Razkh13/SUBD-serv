#pragma once
#include "JSONParser.h"

bool matches(const JsonValue& doc, const JsonValue& query);
bool matchLike(const std::string& str, const std::string& pattern);
bool compareValues(const JsonValue& a, const JsonValue& b, const std::string& op);