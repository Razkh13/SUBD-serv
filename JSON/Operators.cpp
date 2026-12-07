#include "Operators.h"

bool matchLike(const std::string& text, const std::string& pattern) {
    size_t textIndex = 0;
    size_t patternIndex = 0;
    size_t lastWildcardIndex = std::string::npos;
    size_t candidateTextIndex = 0;

    while (textIndex < text.size()) {
        if (patternIndex < pattern.size() &&
            (pattern[patternIndex] == '_' || pattern[patternIndex] == text[textIndex])) {
            ++textIndex;
            ++patternIndex;
        } else if (patternIndex < pattern.size() && pattern[patternIndex] == '%') {
            lastWildcardIndex = patternIndex;
            ++patternIndex;
            candidateTextIndex = textIndex;
        } else if (lastWildcardIndex != std::string::npos) {
            patternIndex = lastWildcardIndex + 1;
            ++candidateTextIndex;
            textIndex = candidateTextIndex;
        } else {
            return false;
        }
    }

    while (patternIndex < pattern.size() && pattern[patternIndex] == '%') {
        ++patternIndex;
    }

    return patternIndex == pattern.size();
}

bool compareValues(const JsonValue& left, const JsonValue& right, const std::string& op) {
    if (op == "$eq") {
        if (left.type == JsonValue::NUL && right.type == JsonValue::NUL) {
            return true;
        }
        if (left.isNum() && right.isNum()) {
            return left.numberValue == right.numberValue;
        }
        if (left.isStr() && right.isStr()) {
            return left.stringValue == right.stringValue;
        }
        if (left.isBool() && right.isBool()) {
            return left.boolValue == right.boolValue;
        }

        return false;
    }

    if (op == "$gt" || op == "$lt") {
        if (left.isNum() && right.isNum()) {
            if (op == "$gt") {
                return left.numberValue > right.numberValue;
            }
            return left.numberValue < right.numberValue;
        }
        if (left.isStr() && right.isStr()) {
            int cmpResult = left.stringValue.compare(right.stringValue);
            if (op == "$gt") {
                return cmpResult > 0;
            }
            return cmpResult < 0;
        }
        return false;
    }

    if (op == "$like") {
        if (left.isStr() && right.isStr()) {
            return matchLike(left.stringValue, right.stringValue);
        }
        return false;
    }

    if (op == "$in") {
        if (!right.isArr()) {
            return false;
        }
        for (const auto& candidate : right.arrayValue) {
            if (compareValues(left, candidate, "$eq")) {
                return true;
            }
        }
        return false;
    }

    return false;
}

bool matches(const JsonValue& doc, const JsonValue& query) {
    if (!query.isObj()) {
        return false;
    }

    for (const auto& entry : query.objectValue) {
        const std::string& field = entry.first;
        const JsonValue& condition = entry.second;

        if (field == "$or") {
            if (!condition.isArr()) {
                return false;
            }
            bool matchedAny = false;
            for (const auto& subQuery : condition.arrayValue) {
                if (matches(doc, subQuery)) {
                    matchedAny = true;
                    break;
                }
            }
            if (!matchedAny) {
                return false;
            }
            continue;
        }

        if (field == "$and") {
            if (!condition.isArr()) {
                return false;
            }
            for (const auto& subQuery : condition.arrayValue) {
                if (!matches(doc, subQuery)) {
                    return false;
                }
            }
            continue;
        }

        const JsonValue* fieldValue = doc.get(field);
        if (fieldValue == nullptr) {
            return false;
        }

        if (condition.isObj()) {
            for (const auto& opEntry : condition.objectValue) {
                if (!compareValues(*fieldValue, opEntry.second, opEntry.first)) {
                    return false;
                }
            }
        } else {
            if (!compareValues(*fieldValue, condition, "$eq")) {
                return false;
            }
        }
    }

    return true;
}