#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "JSONParser.h"

struct DbRequest {
    std::string database;
    std::string operation;
    std::vector<JsonValue> data;
    JsonValue query;
    bool hasQuery = false;
};

struct DbResponse {
    std::string status;
    std::string message;
    std::vector<JsonValue> data;
    std::size_t count = 0;

    static DbResponse ok(const std::string& msg,
                         std::vector<JsonValue> docs = {});
    static DbResponse error(const std::string& msg);
};

class Protocol {
public:
    static bool parseRequest(const std::string& rawJson, 
                     DbRequest& outRequest, std::string& outError);
    static std::string serializeRequest(const DbRequest& request);
    static std::string serializeResponse(const DbResponse& response);
};