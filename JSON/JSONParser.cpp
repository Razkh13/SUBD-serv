#include "JSONParser.h"
#include <sstream>
#include <cctype>

namespace {
std::string escapeJsonString(const std::string& input) {
    std::string escaped = "\"";
    for (char ch : input) {
        if (ch == '\\') {
            escaped += "\\\\";
        } else if (ch == '"') {
            escaped += "\\\"";
        } else if (ch == '\n') {
            escaped += "\\n";
        } else if (ch == '\r') {
            escaped += "\\r";
        } else if (ch == '\t') {
            escaped += "\\t";
        } else {
            escaped += ch;
        }
    }
    return escaped + "\"";
}
}

JsonParser::JsonParser(const std::string& rawText) : source(rawText), position(0) {}

JsonValue JsonParser::parse(const std::string& input) {
    JsonParser parser(input);
    parser.skipWs();
    return parser.parseValue();
}

void JsonParser::skipWs() {
    while (position < source.size() &&
           (source[position] == ' ' || source[position] == '\n' ||
            source[position] == '\r' || source[position] == '\t')) {
        ++position;
    }
}

char JsonParser::peek() {
    if (position < source.size()) {
        return source[position];
    }

    return '\0';
}

char JsonParser::next() {
    if (position < source.size()) {
        return source[position++];
    }

    return '\0';
}

JsonValue JsonParser::parseValue() {
    skipWs();
    char currentChar = peek();

    if (currentChar == '{') {
        return parseObject();
    }
    if (currentChar == '[') {
        return parseArray();
    }
    if (currentChar == '"') {
        return parseString();
    }
    if (currentChar == 't' || currentChar == 'f') {
        return parseBool();
    }
    if (currentChar == 'n') {
        return parseNull();
    }

    return parseNumber();
}

JsonValue JsonParser::parseObject() {
    JsonValue result;
    result.type = JsonValue::OBJ;

    if (peek() != '{') {
        result.type = JsonValue::NUL;
        return result;
    }
    next();
    skipWs();

    if (peek() == '}') {
        next();
        return result;
    }

    while (true) {
        skipWs();
        if (peek() != '"') {
            result.type = JsonValue::NUL;
            return result;
        }

        std::string key = parseStringRaw();
        skipWs();

        if (peek() != ':') {
            result.type = JsonValue::NUL;
            return result;
        }
        next();

        JsonValue fieldValue = parseValue();
        result.objectValue.emplace_back(key, fieldValue);
        skipWs();

        char separator = peek();
        if (separator == '}') {
            next();
            break;
        }
        if (separator != ',') {
            result.type = JsonValue::NUL;
            return result;
        }
        next();
    }

    return result;
}

JsonValue JsonParser::parseArray() {
    JsonValue result;
    result.type = JsonValue::ARR;

    if (peek() != '[') {
        result.type = JsonValue::NUL;
        return result;
    }
    next();
    skipWs();

    if (peek() == ']') {
        next();
        return result;
    }

    while (true) {
        result.arrayValue.push_back(parseValue());
        skipWs();

        char separator = peek();
        if (separator == ']') {
            next();
            break;
        }
        if (separator != ',') {
            result.type = JsonValue::NUL;
            return result;
        }
        next();
    }

    return result;
}

JsonValue JsonParser::parseString() {
    JsonValue result;
    if (peek() != '"') {
        result.type = JsonValue::NUL;
        return result;
    }
    result.type = JsonValue::STR;
    result.stringValue = parseStringRaw();
    return result;
}

std::string JsonParser::parseStringRaw() {
    std::string rawString;
    if (peek() != '"') {
        return rawString;
    }
    next();

    while (position < source.size() && peek() != '"') {
        char currentChar = next();
        if (currentChar == '\\') {
            if (position >= source.size()) {
                break;
            }
            char escapeChar = next();
            if (escapeChar == 'n') {
                rawString += '\n';
            } else if (escapeChar == 't') {
                rawString += '\t';
            } else if (escapeChar == 'r') {
                rawString += '\r';
            } else {
                rawString += escapeChar;
            }
        } else {
            rawString += currentChar;
        }
    }

    if (peek() == '"') {
        next();
    }
    return rawString;
}

JsonValue JsonParser::parseBool() {
    JsonValue result;
    if (source.compare(position, 4, "true") == 0) {
        position += 4;
        result.type = JsonValue::BOOL;
        result.boolValue = true;
    } else if (source.compare(position, 5, "false") == 0) {
        position += 5;
        result.type = JsonValue::BOOL;
        result.boolValue = false;
    } else {
        result.type = JsonValue::NUL;
    }
    return result;
}

JsonValue JsonParser::parseNull() {
    JsonValue result;
    if (source.compare(position, 4, "null") == 0) {
        position += 4;
        result.type = JsonValue::NUL;
    } else {
        result.type = JsonValue::NUL;
    }
    return result;
}

JsonValue JsonParser::parseNumber() {
    JsonValue result;
    size_t startPos = position;

    if (peek() == '-') {
        ++position;
    }

    while (position < source.size() &&
           (std::isdigit(static_cast<unsigned char>(source[position])) ||
            source[position] == '.' || source[position] == 'e' ||
            source[position] == 'E' || source[position] == '+' ||
            source[position] == '-')) {
        ++position;
    }

    if (position == startPos) {
        result.type = JsonValue::NUL;
        return result;
    }

    try {
        result.numberValue = std::stod(source.substr(startPos, position - startPos));
        result.type = JsonValue::NUM;
    } catch (...) {
        result.type = JsonValue::NUL;
    }
    return result;
}

std::string toJsonString(const JsonValue& value) {
    if (value.type == JsonValue::NUL) {
        return "null";
    }

    if (value.type == JsonValue::BOOL) {
        return value.boolValue ? "true" : "false";
    }

    if (value.type == JsonValue::NUM) {
        std::ostringstream outStream;
        outStream << value.numberValue;
        std::string formatted = outStream.str();

        if (formatted.find('.') != std::string::npos) {
            formatted.erase(formatted.find_last_not_of('0') + 1);
            if (!formatted.empty() && formatted.back() == '.') {
                formatted.pop_back();
            }
        }

        return formatted;
    }

    if (value.type == JsonValue::STR) {
        return escapeJsonString(value.stringValue);
    }

    if (value.type == JsonValue::ARR) {
        std::string serialized = "[";
        for (size_t i = 0; i < value.arrayValue.size(); ++i) {
            if (i > 0) {
                serialized += ", ";
            }
            serialized += toJsonString(value.arrayValue[i]);
        }
        return serialized + "]";
    }

    std::string serialized = "{";
    for (size_t i = 0; i < value.objectValue.size(); ++i) {
        if (i > 0) {
            serialized += ", ";
        }
        serialized += escapeJsonString(value.objectValue[i].first) + ": " +
                      toJsonString(value.objectValue[i].second);
    }

    return serialized + "}";
}