#pragma once
#include <string>
#include <vector>
#include <utility>

struct JsonValue {
    enum Type {
        NUL,
        BOOL,
        NUM,
        STR,
        ARR,
        OBJ
    } type = NUL;

    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> arrayValue;
    std::vector<std::pair<std::string, JsonValue>> objectValue;

    bool isObj() const {
        return type == OBJ;
    }

    bool isNum() const {
        return type == NUM;
    }

    bool isStr() const {
        return type == STR;
    }

    bool isArr() const {
        return type == ARR;
    }

    bool isBool() const {
        return type == BOOL;
    }

    const JsonValue* get(const std::string& key) const {
        if (type != OBJ) {
            return nullptr;
        }

        for (const auto& entry : objectValue) {
            if (entry.first == key) {
                return &entry.second;
            }
        }

        return nullptr;
    }

    static JsonValue makeNum(double number) {
        JsonValue result;
        result.type = NUM;
        result.numberValue = number;
        return result;
    }
};

class JsonParser {
public:
    static JsonValue parse(const std::string& input);

private:
    std::string source;
    size_t position = 0;

    explicit JsonParser(const std::string& rawText);
    void skipWs();
    char peek();
    char next();
    JsonValue parseValue();
    JsonValue parseObject();
    JsonValue parseArray();
    JsonValue parseString();
    std::string parseStringRaw();
    JsonValue parseBool();
    JsonValue parseNull();
    JsonValue parseNumber();
};

std::string toJsonString(const JsonValue& value);