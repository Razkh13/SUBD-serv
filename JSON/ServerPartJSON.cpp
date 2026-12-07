#include "ServerPartJSON.h"

DbResponse DbResponse::ok(const std::string& msg, std::vector<JsonValue> docs) {
    DbResponse resp;
    resp.status = "success";
    resp.message = msg;
    resp.count = docs.size();
    resp.data = std::move(docs);

    return resp;
}

DbResponse DbResponse::error(const std::string& msg) {
    DbResponse resp;
    resp.status = "error";
    resp.message = msg;
    resp.count = 0;
    resp.data.clear();

    return resp;
}

bool Protocol::parseRequest(const std::string& rawJson,
                            DbRequest& outRequest,
                            std::string& outError) {
    outRequest = DbRequest{};
    outError.clear();

    if (rawJson.empty()) {
        outError = "Empty request payload";
        return false;
    }

    JsonValue root = JsonParser::parse(rawJson);
    if (!root.isObj()) {
        outError = "Request must be a valid JSON object";
        return false;
    }

    const JsonValue* dbField = root.get("database");
    if (dbField == nullptr || !dbField->isStr() || dbField->stringValue.empty()) {
        outError = "Missing or invalid 'database' field";

        return false;
    }
    outRequest.database = dbField->stringValue;

    const JsonValue* opField = root.get("operation");
    if (opField == nullptr || !opField->isStr()) {
        outError = "Missing or invalid 'operation' field";

        return false;
    }
    outRequest.operation = opField->stringValue;

    if (outRequest.operation != "insert" &&
        outRequest.operation != "find" &&
        outRequest.operation != "delete") {
        outError = "Unsupported operation: " + outRequest.operation;

        return false;
    }

    const JsonValue* dataField = root.get("data");
    if (outRequest.operation == "insert") {
        if (dataField == nullptr || !dataField->isArr() || dataField->arrayValue.empty()) {
            outError = "'insert' requires a non-empty 'data' array";

            return false;
        }
        for (const auto& item : dataField->arrayValue) {
            if (!item.isObj()) {
                outError = "Each item in 'data' must be a JSON object";
                
                return false;
            }
            outRequest.data.push_back(item);
        }
    } else if (dataField != nullptr && !dataField->isArr()) {
        outError = "'data' field must be an array";
        return false;
    }

    const JsonValue* queryField = root.get("query");
    if (queryField != nullptr && queryField->type != JsonValue::NUL) {
        if (!queryField->isObj()) {
            outError = "'query' field must be a JSON object";
            return false;
        }
        outRequest.query = *queryField;
        outRequest.hasQuery = true;
    } else {
        outRequest.query = JsonValue{};
        outRequest.query.type = JsonValue::OBJ;
        outRequest.hasQuery = false;
    }

    return true;
}

std::string Protocol::serializeRequest(const DbRequest& request) {
    JsonValue root;
    root.type = JsonValue::OBJ;

    JsonValue dbVal;
    dbVal.type = JsonValue::STR;
    dbVal.stringValue = request.database;
    root.objectValue.emplace_back("database", dbVal);

    JsonValue opVal;
    opVal.type = JsonValue::STR;
    opVal.stringValue = request.operation;
    root.objectValue.emplace_back("operation", opVal);

    JsonValue dataVal;
    dataVal.type = JsonValue::ARR;
    dataVal.arrayValue = request.data;
    root.objectValue.emplace_back("data", dataVal);

    JsonValue queryVal = request.hasQuery ? request.query : JsonValue{};
    if (!request.hasQuery) {
        queryVal.type = JsonValue::OBJ;
    }
    root.objectValue.emplace_back("query", queryVal);

    return toJsonString(root);
}

std::string Protocol::serializeResponse(const DbResponse& response) {
    JsonValue root;
    root.type = JsonValue::OBJ;

    JsonValue statusVal;
    statusVal.type = JsonValue::STR;
    statusVal.stringValue = response.status;
    root.objectValue.emplace_back("status", statusVal);

    JsonValue msgVal;
    msgVal.type = JsonValue::STR;
    msgVal.stringValue = response.message;
    root.objectValue.emplace_back("message", msgVal);

    JsonValue dataVal;
    dataVal.type = JsonValue::ARR;
    dataVal.arrayValue = response.data;
    root.objectValue.emplace_back("data", dataVal);

    root.objectValue.emplace_back("count", JsonValue::makeNum(static_cast<double>(response.count)));

    return toJsonString(root);
}